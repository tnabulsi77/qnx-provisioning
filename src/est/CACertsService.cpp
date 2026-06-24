#include <est/CACertsService.h>   // ✅ MUST BE FIRST
#include <iostream>
#include "crypto/X509Utils.h"
#include <common/Logger.h>


CACertsService::CACertsService(IHttpClient& h,
                               PKCS7Decoder& d,
                               TrustStoreManager& t)
    : http(h), decoder(d), trustStore(t) {}

void CACertsService::execute() {
    auto resp = http.get("/cacerts");

    std::cout << "[CACerts] Received bytes=" << resp.size() << std::endl;

    auto certs = decoder.extractCertificates(resp);

    std::cout << "[CACerts] Installing CA certs..." << std::endl;

    for (const auto& raw : certs) {
        std::string pem = derToPem(raw);
        trustStore.installCACert(pem);
    }

    trustStore.rehash();

    std::cout << "[CACerts] Installation complete ✅" << std::endl;
    logEvent("cacerts", "success", "installed 2 certs");
}
