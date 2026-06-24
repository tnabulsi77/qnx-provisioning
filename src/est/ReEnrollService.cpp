#include "est/ReEnrollService.h"
#include <openssl/x509.h>
#include <openssl/pem.h>
#include <ctime>
#include <fstream>
#include <unistd.h>  // rename()

#include <iostream>

#include "trust/TrustStoreManager.h"
#include "crypto/X509Utils.h"   // derToPem

#include <vector>
#include <string>


#include <common/Logger.h>


ReEnrollService::ReEnrollService(IHttpClient& http,
                                 PKCS7Decoder& decoder)
    : http_(http), decoder_(decoder) {}


static bool isValidReEnrollResponse(const ByteBuffer& response)
{
    if (response.empty()) {
        std::cerr << "[ReEnroll] Empty response" << std::endl;
        return false;
    }

    if (response.size() < 500) {
        std::cerr << "[ReEnroll] Response too small: " << response.size() << std::endl;
        return false;
    }

    std::string prefix(reinterpret_cast<const char*>(response.data()),
                       std::min<size_t>(response.size(), 20));

    if (prefix.find("<html") != std::string::npos ||
        prefix.find("<!DOCTYPE") != std::string::npos) {
        std::cerr << "[ReEnroll] HTML response detected" << std::endl;
        return false;
    }

    return true;
}


bool ReEnrollService::isExpiringSoon(const std::string& certPath,
                                     int daysThreshold)
{
    FILE* fp = fopen(certPath.c_str(), "r");
    if (!fp) return true;

    X509* cert = PEM_read_X509(fp, nullptr, nullptr, nullptr);
    fclose(fp);

    if (!cert) return true;

    ASN1_TIME* notAfter = X509_get_notAfter(cert);

    int days = 0, seconds = 0;
    ASN1_TIME_diff(&days, &seconds, nullptr, notAfter);

    X509_free(cert);

    return days < daysThreshold;
}


bool ReEnrollService::needsReenroll(const std::string& certPath,
                                    int daysThreshold)
{
    return isExpiringSoon(certPath, daysThreshold);
}

static bool writeCertAtomic(const std::string& path,
                            const ByteBuffer& der)
{
    std::string tmp = path + ".tmp";

    BIO* mem = BIO_new_mem_buf(der.data(), der.size());
    if (!mem) return false;

    X509* cert = d2i_X509_bio(mem, nullptr);
    BIO_free(mem);

    if (!cert) {
        std::cerr << "[ReEnroll] Failed to parse DER cert" << std::endl;
        return false;
    }

    FILE* f = fopen(tmp.c_str(), "w");
    if (!f) {
        X509_free(cert);
        return false;
    }

    // ✅ Write PEM
    if (!PEM_write_X509(f, cert)) {
        std::cerr << "[ReEnroll] Failed to write PEM cert" << std::endl;
        fclose(f);
        X509_free(cert);
        return false;
    }

    fclose(f);
    X509_free(cert);

    // ✅ atomic replace
    if (rename(tmp.c_str(), path.c_str()) != 0) {
        remove(tmp.c_str());
        return false;
    }

    return true;
}

bool ReEnrollService::reenroll(const ByteBuffer& csr)
{
    ByteBuffer response;

    Headers headers = {
        {"Content-Type", "application/pkcs10"},
        {"Accept", "application/pkcs7-mime"}
    };

    try {
        response = http_.post("/reenroll", csr, headers);
        logEvent("reenroll", "start", "sending CSR");

    }
    catch (...) {
        std::cerr << "[ReEnroll] HTTP error" << std::endl;
        logEvent("reenroll_http", "fail", "HTTP request failed");
        return false;
    }

    std::cout << "[ReEnroll] Received bytes=" << response.size() << std::endl;

    if (!isValidReEnrollResponse(response)) {
    	logEvent("reenroll_validate", "fail", "invalid response");
        return false;
    }
    logEvent("reenroll_validate", "success", "valid PKCS7 response");

    std::vector<ByteBuffer> certs;

    try {
        certs = decoder_.extractCertificates(response);
        logEvent("reenroll_pkcs7", "success", "certs=" + std::to_string(certs.size()));
    }
    catch (...) {
        std::cerr << "[ReEnroll] PKCS7 parsing failed" << std::endl;
        logEvent("reenroll_pkcs7", "fail", "parse error");
        return false;
    }

    if (certs.empty()) {
        std::cerr << "[ReEnroll] No certificates extracted" << std::endl;
        logEvent("reenroll_cert", "fail", "no certs extracted");
        return false;
    }

    if (certs[0].size() < 500) {
        std::cerr << "[ReEnroll] Cert too small — suspicious" << std::endl;
        logEvent("reenroll_cert", "fail", "cert too small");
        return false;
    }

    logEvent("reenroll_cert", "success", "leaf cert valid");

    if (!writeCertAtomic("/etc/ssl/device/device.crt", certs[0])) {
        std::cerr << "[ReEnroll] Failed to write cert" << std::endl;
        logEvent("reenroll_write", "fail", "atomic write failed");
        return false;
    }
    logEvent("reenroll_write", "success", "cert updated");

    std::cout << "[ReEnroll] Certificate updated safely ✅" << std::endl;
    logEvent("reenroll", "success", "cert rotated");
    return true;

}




