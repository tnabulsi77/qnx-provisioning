#pragma once

#include <transport/IHttpClient.h>
#include <crypto/PKCS7Decoder.h>
#include <trust/TrustStoreManager.h>   // ✅ THIS WAS MISSING

class CACertsService {
public:
    CACertsService(IHttpClient& http,
                   PKCS7Decoder& decoder,
                   TrustStoreManager& trustStore);

    void execute();

private:
    IHttpClient& http;
    PKCS7Decoder& decoder;
    TrustStoreManager& trustStore;
};
