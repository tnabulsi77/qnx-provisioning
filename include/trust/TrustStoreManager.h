#pragma once
#include <string>

class TrustStoreManager {
public:
	explicit TrustStoreManager(const std::string& caPath);

    void installCACert(const std::string& pem);
    void rehash();

private:
    std::string caPath_;
    std::string certDir_;

    bool isCACert(const std::string& pem);
    bool isRootCA(const std::string& pem);
};
