#include <est/EnrollmentService.h>

#include <openssl/pem.h>
#include <openssl/x509.h>

#include <iostream>
#include <stdexcept>

#include <trust/TrustStoreManager.h>

#include <crypto/X509Utils.h>

#include <common/Logger.h>

// ============================================================
// Helper: save DER cert → PEM file
// ============================================================

static void writeCertPEM(const ByteBuffer& der,
                         const std::string& path)
{
    const unsigned char* ptr = der.data();
    X509* cert = d2i_X509(nullptr, &ptr, der.size());

    if (!cert) {
        throw std::runtime_error("Failed to parse device cert");
    }

    FILE* fp = fopen(path.c_str(), "w");
    if (!fp) {
        X509_free(cert);
        throw std::runtime_error("Failed to open file for device cert");
    }

    PEM_write_X509(fp, cert);
    fclose(fp);

    X509_free(cert);
}

// ============================================================
// Enrollment flow
// ============================================================

EnrollmentService::EnrollmentService(IHttpClient& h,
                                     PKCS7Decoder& d)
    : http(h), decoder(d) {}

void EnrollmentService::enroll(const ByteBuffer& csr)
{
    std::cout << "[Enroll] Sending CSR to /simpleenroll" << std::endl;

    Headers headers = {
        {"Content-Type", "application/pkcs10"}
    };

    auto response = http.post("/simpleenroll", csr, headers);

    std::cout << "[Enroll] Received bytes=" << response.size() << std::endl;

    if (response.empty()) {
        throw std::runtime_error("Empty response from server");
    }

    if (response.size() < 100) {
        std::cout << "[Enroll] WARNING: response too small, likely error page" << std::endl;
        std::string err(response.begin(), response.end());
        std::cout << "[Enroll] Server response:\n" << err << std::endl;
        throw std::runtime_error("Server returned non-PKCS7 response");
    }

    // ✅ Decode PKCS#7
    auto certs = decoder.extractCertificates(response);

    if (certs.empty()) {
        throw std::runtime_error("No certificates in enrollment response");
    }

    std::cout << "[Enroll] Received " << certs.size()
              << " cert(s)" << std::endl;

    // ✅ NEW ✅ Install CA certificates (root + intermediate)
    TrustStoreManager trust("/usr/ssl/certs");

    std::cout << "[TrustStore] Installing CA certs..." << std::endl;

    for (const auto& raw : certs) {
        std::string pem = derToPem(raw);
        trust.installCACert(pem);
    }

    trust.rehash();

    std::cout << "[TrustStore] Installation complete" << std::endl;

    // ✅ EXISTING ✅ Install device certificate
    writeCertPEM(certs[0], deviceCertPath);

    std::cout << "[Enroll] Device certificate installed: "
              << deviceCertPath << std::endl;
    logEvent("enroll", "success", "device cert issued");

}
