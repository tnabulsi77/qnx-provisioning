#pragma once

#include <transport/IHttpClient.h>
#include <crypto/PKCS7Decoder.h>

class EnrollmentService {
public:
    EnrollmentService(IHttpClient& http,
                      PKCS7Decoder& decoder);

    void enroll(const ByteBuffer& csr);

private:
    IHttpClient& http;
    PKCS7Decoder& decoder;

    std::string deviceCertPath = "/etc/ssl/device/device.crt";
};
