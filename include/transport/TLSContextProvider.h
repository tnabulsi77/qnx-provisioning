#pragma once

#include <string>

class ITLSContextProvider {
public:
    virtual ~ITLSContextProvider() = default;

    virtual std::string getCAPath() = 0;
    virtual std::string getClientCert() = 0;
    virtual std::string getClientKey() = 0;
};
