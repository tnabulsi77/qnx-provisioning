#pragma once

#include <vector>
#include <string>
#include <memory>

#include "transport/IHttpClient.h"
#include "crypto/PKCS7Decoder.h"

class ReEnrollService {
public:
    ReEnrollService(IHttpClient& http,
                    PKCS7Decoder& decoder);

    bool needsReenroll(const std::string& certPath, int daysThreshold);

    bool reenroll(const std::vector<uint8_t>& csr);

private:
    IHttpClient& http_;
    PKCS7Decoder& decoder_;

    bool isExpiringSoon(const std::string& certPath, int daysThreshold);
    std::vector<uint8_t> loadCertificate(const std::string& path);
    bool writeCertificateAtomic(const std::string& path,
                                const std::vector<uint8_t>& cert);
};
