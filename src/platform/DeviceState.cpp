#include "platform\DeviceState.h"

#include <unistd.h>
#include <cstdio>
#include <string>

#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/evp.h>
#include <openssl/rsa.h>

// Returns nullptr on failure; caller must X509_free()
static X509* loadCert(const std::string& path)
{
    FILE* f = fopen(path.c_str(), "r");
    if (!f) return nullptr;
    X509* cert = PEM_read_X509(f, nullptr, nullptr, nullptr);
    fclose(f);
    return cert;
}

// Returns nullptr on failure; caller must EVP_PKEY_free()
static EVP_PKEY* loadKey(const std::string& path)
{
    FILE* f = fopen(path.c_str(), "r");
    if (!f) return nullptr;
    EVP_PKEY* key = PEM_read_PrivateKey(f, nullptr, nullptr, nullptr);
    fclose(f);
    return key;
}

DeviceState DeviceStateManager::detect(
    const std::string& keyPath,
    const std::string& certPath)
{
    bool keyExists =
        (access(keyPath.c_str(), F_OK) == 0);

    bool certExists =
        (access(certPath.c_str(), F_OK) == 0);

    if (!keyExists && !certExists)
    {
        return DeviceState::MissingKeyAndCert;
    }

    if (!keyExists)
    {
        return DeviceState::MissingKey;
    }

    if (!certExists)
    {
        return DeviceState::MissingCert;
    }

    // Attempt to parse the private key
    EVP_PKEY* pkey = loadKey(keyPath);
    if (!pkey)
    {
        return DeviceState::CorruptKey;
    }

    // Attempt to parse the certificate
    X509* cert = loadCert(certPath);
    if (!cert)
    {
        EVP_PKEY_free(pkey);
        return DeviceState::CorruptCert;
    }

    // Verify the cert's public key matches the private key
    EVP_PKEY* certPubKey = X509_get_pubkey(cert);
    int match = (certPubKey != nullptr) &&
                (EVP_PKEY_eq(pkey, certPubKey) == 1);

    if (certPubKey) EVP_PKEY_free(certPubKey);
    X509_free(cert);
    EVP_PKEY_free(pkey);

    if (!match)
    {
        return DeviceState::CertKeyMismatch;
    }

    return DeviceState::Valid;
}

RequiredAction DeviceStateManager::determineAction(
    DeviceState state) const
{
    switch (state)
    {
        case DeviceState::MissingKey:
        case DeviceState::MissingCert:
        case DeviceState::MissingKeyAndCert:
        case DeviceState::CorruptCert:
        case DeviceState::CorruptKey:
        case DeviceState::CertKeyMismatch:
            return RequiredAction::FullEnroll;

        case DeviceState::MissingBootstrapCA:
        case DeviceState::InvalidSystemTime:
            return RequiredAction::Abort;

        case DeviceState::Valid:
            return RequiredAction::None;
    }

    return RequiredAction::Abort;
}

const char* DeviceStateManager::toString(
    DeviceState state)
{
    switch (state)
    {
        case DeviceState::Valid:
            return "Valid";

        case DeviceState::MissingKey:
            return "MissingKey";

        case DeviceState::MissingCert:
            return "MissingCert";

        case DeviceState::MissingKeyAndCert:
            return "MissingKeyAndCert";

        case DeviceState::CorruptCert:
            return "CorruptCert";

        case DeviceState::CorruptKey:
            return "CorruptKey";

        case DeviceState::CertKeyMismatch:
            return "CertKeyMismatch";

        case DeviceState::MissingBootstrapCA:
            return "MissingBootstrapCA";

        case DeviceState::InvalidSystemTime:
            return "InvalidSystemTime";
    }

    return "Unknown";
}
