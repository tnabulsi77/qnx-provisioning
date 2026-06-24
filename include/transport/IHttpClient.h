#pragma once

#include <vector>
#include <string>
#include <utility>   // ✅ REQUIRED for std::pair

// ✅ Define shared types HERE
using ByteBuffer = std::vector<unsigned char>;
using Headers = std::vector<std::pair<std::string, std::string>>;

class IHttpClient {
public:
    virtual ~IHttpClient() = default;

    virtual ByteBuffer get(const std::string& url) = 0;

    virtual ByteBuffer post(const std::string& url,
                            const ByteBuffer& body,
                            const Headers& headers) = 0;
};
