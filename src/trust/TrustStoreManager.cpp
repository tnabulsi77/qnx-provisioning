#include "trust/TrustStoreManager.h"

#include <fstream>
#include <iostream>
#include <cstdlib>

#include <openssl/x509.h>
#include <openssl/pem.h>
#include <openssl/x509v3.h>

// ============================================================
// Constructor
// ============================================================

#include "trust/TrustStoreManager.h"

TrustStoreManager::TrustStoreManager(const std::string& caPath)
    : caPath_(caPath) {
}
// ============================================================
// Install CA Certificate (CLEAN version)
// ============================================================

void TrustStoreManager::installCACert(const std::string& pem)
{
    if (!isCACert(pem)) {
        std::cout << "[TrustStore] Skipping non-CA cert" << std::endl;
        return;
    }

    std::string path;

    if (isRootCA(pem)) {
        path = certDir_ + "/root_ca.crt";
    } else {
        path = certDir_ + "/intermediate_ca.crt";
    }

    // ✅ Idempotent: skip if exists
    std::ifstream check(path);
    if (check.good()) {
        std::cout << "[TrustStore] Cert already exists: " << path << std::endl;
        return;
    }

    // ✅ Write canonical file
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        std::cerr << "[TrustStore] Failed to open for write: " << path << std::endl;
        return;
    }

    out << pem;
    out.close();

    std::cout << "[TrustStore] Wrote cert: " << path << std::endl;
}

// ============================================================
// Detect CA cert using Basic Constraints
// ============================================================

bool TrustStoreManager::isCACert(const std::string& pem)
{
    BIO* bio = BIO_new_mem_buf(pem.data(), pem.size());
    if (!bio) return false;

    X509* cert = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);

    if (!cert) return false;

    BASIC_CONSTRAINTS* bc =
        (BASIC_CONSTRAINTS*)X509_get_ext_d2i(cert, NID_basic_constraints, nullptr, nullptr);

    bool isCA = (bc && bc->ca);

    if (bc) BASIC_CONSTRAINTS_free(bc);
    X509_free(cert);

    return isCA;
}

// ============================================================
// Detect Root CA (self-signed)
// ============================================================

bool TrustStoreManager::isRootCA(const std::string& pem)
{
    BIO* bio = BIO_new_mem_buf(pem.data(), pem.size());
    if (!bio) return false;

    X509* cert = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);

    if (!cert) return false;

    // ✅ Root CA = self-issued
    bool isRoot = (X509_check_issued(cert, cert) == X509_V_OK);

    X509_free(cert);
    return isRoot;
}

// ============================================================
// Rehash directory (OpenSSL owns hash symlinks)
// ============================================================

void TrustStoreManager::rehash()
{
    std::string cmd = "openssl rehash " + certDir_;

    std::cout << "[TrustStore] Running: " << cmd << std::endl;

    int rc = system(cmd.c_str());

    if (rc != 0) {
        std::cerr << "[TrustStore] Rehash failed ❌" << std::endl;
        throw std::runtime_error("rehash failed");
    }

    std::cout << "[TrustStore] Rehash complete ✅" << std::endl;
}

