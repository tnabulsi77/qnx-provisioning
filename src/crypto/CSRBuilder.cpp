#include <crypto/CSRBuilder.h>

#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>

#include <iostream>
#include <stdexcept>
#include <fstream>

// ============================================================
// Helper: write private key to file (PEM)
// ============================================================

static void writePrivateKey(EVP_PKEY* pkey, const std::string& path)
{
    FILE* fp = fopen(path.c_str(), "w");
    if (!fp) {
        throw std::runtime_error("Failed to write private key");
    }

    PEM_write_PrivateKey(fp, pkey, nullptr, nullptr, 0, nullptr, nullptr);
    fclose(fp);
}

// ============================================================
// Generate CSR (EVP-based)
// ============================================================


ByteBuffer CSRBuilder::generateCSR(
    const std::string& keyPath,
    const std::string& commonName)
{
	std::cout << "[CSR] Generating key + CSR for CN=" << commonName << std::endl;

    EVP_PKEY* pkey = nullptr;
    EVP_PKEY_CTX* pctx = nullptr;

    // ============================
    // Generate RSA key
    // ============================
    pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, nullptr);
    if (!pctx) throw std::runtime_error("Failed to create PKEY_CTX");

    if (EVP_PKEY_keygen_init(pctx) <= 0)
        throw std::runtime_error("Keygen init failed");

    if (EVP_PKEY_CTX_set_rsa_keygen_bits(pctx, 2048) <= 0)
        throw std::runtime_error("Set RSA bits failed");

    if (EVP_PKEY_keygen(pctx, &pkey) <= 0)
        throw std::runtime_error("Keygen failed");

    EVP_PKEY_CTX_free(pctx);

    writePrivateKey(
        pkey,
        keyPath);

    std::cout
        << "[CSR] Private key written: "
        << keyPath
        << std::endl;



    // ============================
    // Create CSR
    // ============================
    X509_REQ* req = X509_REQ_new();
    if (!req) throw std::runtime_error("Failed to create CSR");

    // ✅ correct version
    X509_REQ_set_version(req, 0);

    // ✅ subject
    X509_NAME* name = X509_NAME_new();
    if (!name) throw std::runtime_error("Failed to create name");

    if (!X509_NAME_add_entry_by_txt(
            name, "CN", MBSTRING_ASC,
            (unsigned char*)commonName.c_str(),
            -1, -1, 0))
        throw std::runtime_error("Failed to set CN");

    if (!X509_REQ_set_subject_name(req, name))
        throw std::runtime_error("Failed to set subject");

    // ✅ DO NOT free name here

    // ✅ set key
    if (!X509_REQ_set_pubkey(req, pkey))
        throw std::runtime_error("Failed to set pubkey");

    // ✅ sign CSR
    if (!X509_REQ_sign(req, pkey, EVP_sha256()))
        throw std::runtime_error("Failed to sign CSR");

    // ============================
    // Encode to DER
    // ============================
    int len = i2d_X509_REQ(req, nullptr);
    if (len <= 0)
        throw std::runtime_error("Failed to get CSR length");

    ByteBuffer csr(len);
    unsigned char* ptr = csr.data();

    i2d_X509_REQ(req, &ptr);

    // ============================
    // Cleanup
    // ============================
    X509_REQ_free(req);
    EVP_PKEY_free(pkey);

    std::cout << "[CSR] CSR generated, size=" << csr.size() << std::endl;

    return csr;
}



std::vector<uint8_t> CSRBuilder::generateCSRFromExistingKey(
    const std::string& keyPath,
    const std::string& commonName)
{
    std::cout << "[CSR] Generating CSR using EXISTING key: " << keyPath << std::endl;

    FILE* fp = fopen(keyPath.c_str(), "r");
    if (!fp) {
        throw std::runtime_error("Failed to open private key");
    }

    EVP_PKEY* pkey = PEM_read_PrivateKey(fp, nullptr, nullptr, nullptr);
    fclose(fp);

    if (!pkey) {
        throw std::runtime_error("Failed to read private key");
    }

    X509_REQ* req = X509_REQ_new();
    X509_REQ_set_pubkey(req, pkey);

    X509_NAME* name = X509_NAME_new();
    X509_NAME_add_entry_by_txt(
        name, "CN", MBSTRING_ASC,
        (unsigned char*)commonName.c_str(),
        -1, -1, 0
    );

    X509_REQ_set_subject_name(req, name);
    X509_REQ_sign(req, pkey, EVP_sha256());

    // Convert to DER
    int len = i2d_X509_REQ(req, nullptr);
    std::vector<uint8_t> der(len);

    unsigned char* p = der.data();
    i2d_X509_REQ(req, &p);

    X509_REQ_free(req);
    EVP_PKEY_free(pkey);

    std::cout << "[CSR] CSR generated (reuse key), size=" << der.size() << std::endl;

    return der;
}

