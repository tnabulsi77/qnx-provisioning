#pragma once

#include <memory>
#include <string>
#include <vector>

// ✅ Use local include (same folder)
#include "IHttpClient.h"
#include "TLSContextProvider.h"


struct HttpResponse
{
    ByteBuffer body;
    std::string deviceSerial;
};


class CurlHttpClient : public IHttpClient {
public:
    CurlHttpClient(std::shared_ptr<ITLSContextProvider> tls);

    ByteBuffer get(const std::string& url) override;

    ByteBuffer post(const std::string& url,
                    const ByteBuffer& body,
                    const Headers& headers) override;

    void setTlsContext(std::shared_ptr<ITLSContextProvider> ctx);

private:
    std::shared_ptr<ITLSContextProvider> tlsContext;
};
