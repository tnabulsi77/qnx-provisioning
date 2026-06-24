#pragma once

#include <vector>
#include <string>

using ByteBuffer = std::vector<unsigned char>;

class CSRBuilder {
public:

	ByteBuffer generateCSR(
	    const std::string& keyPath,
	    const std::string& commonName);


    std::vector<uint8_t> generateCSRFromExistingKey(
        const std::string& keyPath,
        const std::string& commonName
    );

private:
    std::string privateKeyPath = "/etc/ssl/device/device.key";
};
