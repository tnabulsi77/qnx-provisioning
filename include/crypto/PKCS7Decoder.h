#pragma once

#include <vector>
#include <string>

using ByteBuffer = std::vector<unsigned char>;

class PKCS7Decoder {
public:
    std::vector<ByteBuffer> extractCertificates(const ByteBuffer& pkcs7Data);
};
