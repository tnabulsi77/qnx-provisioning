#include <crypto/PKCS7Decoder.h>

#include <openssl/pkcs7.h>
#include <openssl/x509.h>
#include <openssl/err.h>

#include <iostream>
#include <stdexcept>

// ============================================================
// Extract certificates from PKCS#7 (DER)
// ============================================================

std::vector<ByteBuffer>
PKCS7Decoder::extractCertificates(const ByteBuffer& pkcs7Data)
{
    std::vector<ByteBuffer> certs;

    if (pkcs7Data.empty()) {
        throw std::runtime_error("PKCS7 data is empty");
    }

    const unsigned char* ptr = pkcs7Data.data();

    // ✅ Parse DER PKCS#7
    PKCS7* p7 = d2i_PKCS7(nullptr, &ptr, pkcs7Data.size());
    if (!p7) {
        std::cerr << "[PKCS7] Failed to parse DER PKCS#7" << std::endl;
        ERR_print_errors_fp(stderr);
        throw std::runtime_error("Failed to parse PKCS7");
    }

    // ✅ Extract cert stack
    STACK_OF(X509)* stack = nullptr;

    // Handle both signed and degenerate PKCS7
    if (PKCS7_type_is_signed(p7)) {
        stack = p7->d.sign->cert;
    } else if (PKCS7_type_is_signedAndEnveloped(p7)) {
        stack = p7->d.signed_and_enveloped->cert;
    } else {
        PKCS7_free(p7);
        throw std::runtime_error("Unsupported PKCS7 type");
    }

    if (!stack) {
        PKCS7_free(p7);
        throw std::runtime_error("No certificates found in PKCS7");
    }

    int numCerts = sk_X509_num(stack);
    std::cout << "[PKCS7] Found " << numCerts << " certificates" << std::endl;

    for (int i = 0; i < numCerts; i++) {
        X509* cert = sk_X509_value(stack, i);
        if (!cert) continue;

        int len = i2d_X509(cert, nullptr);
        if (len <= 0) {
            std::cerr << "[PKCS7] Failed to compute DER length" << std::endl;
            continue;
        }

        ByteBuffer buffer(len);
        unsigned char* outPtr = buffer.data();

        i2d_X509(cert, &outPtr);

        certs.push_back(buffer);
    }

    PKCS7_free(p7);

    std::cout << "[PKCS7] Extraction complete, certs=" << certs.size() << std::endl;

    return certs;
}
