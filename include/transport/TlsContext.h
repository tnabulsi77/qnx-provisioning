#pragma once

#include <string>
#include "transport/TLSContextProvider.h"

class TlsContext : public ITLSContextProvider {
public:
    TlsContext(const std::string& certPath,
               const std::string& keyPath,
               const std::string& caPath = "/etc/ssl/certs")
        : certPath_(certPath),
          keyPath_(keyPath),
          caPath_(caPath) {}

    virtual ~TlsContext() = default;

    // ✅ MUST match interface EXACTLY
    std::string getCAPath() override {
        return caPath_;
    }

    std::string getClientCert() override {
        return certPath_;
    }

    std::string getClientKey() override {
        return keyPath_;
    }

    bool isValid() const {
        return !certPath_.empty() && !keyPath_.empty();
    }

private:
    std::string certPath_;
    std::string keyPath_;
    std::string caPath_;
};
