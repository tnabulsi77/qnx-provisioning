#include <transport/CurlHttpClient.h>

#include <curl/curl.h>
#include <iostream>
#include <stdexcept>

#include <fstream>

// ============================================================
// Device serial returned by EST server
// ============================================================

static std::string g_deviceSerial;


// ============================================================
// Response header callback
// ============================================================

static size_t headerCallback(
    char* buffer,
    size_t size,
    size_t nitems,
    void* userdata)
{
    (void)userdata;

    size_t total = size * nitems;

    std::string header(buffer, total);

    const std::string prefix =
        "X-Device-Serial:";

    if (header.find(prefix) == 0)
    {
        g_deviceSerial =
            header.substr(prefix.length());

        // trim leading whitespace
        while (!g_deviceSerial.empty() &&
               (g_deviceSerial.front() == ' ' ||
                g_deviceSerial.front() == '\t'))
        {
            g_deviceSerial.erase(0, 1);
        }

        // trim CR/LF
        while (!g_deviceSerial.empty() &&
               (g_deviceSerial.back() == '\r' ||
                g_deviceSerial.back() == '\n'))
        {
            g_deviceSerial.pop_back();
        }

        std::cout
            << "[DeviceSerial] "
            << g_deviceSerial
            << std::endl;
    }

    return total;
}

// ============================================================
// Internal helper: write callback (binary-safe)
// ============================================================

static size_t writeCallback(char* ptr, size_t size, size_t nmemb, void* userdata)
{
    size_t totalSize = size * nmemb;

    ByteBuffer* buffer = static_cast<ByteBuffer*>(userdata);
    buffer->insert(buffer->end(), ptr, ptr + totalSize);

    return totalSize;
}

// ============================================================
// Constructor
// ============================================================

CurlHttpClient::CurlHttpClient(std::shared_ptr<ITLSContextProvider> tls)
    : tlsContext(tls)
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
    std::cout << "[CurlHttpClient initialized]" << std::endl;
}

// ============================================================
// GET request
// ============================================================

ByteBuffer CurlHttpClient::get(const std::string& url)
{
    std::cout << "[Curl] GET: " << url << std::endl;

    CURL* curl = curl_easy_init();
    if (!curl) {
        throw std::runtime_error("Failed to init CURL");
    }

    ByteBuffer response;

    std::string fullUrl = "https://provisioning.local:8443" + url;
    curl_easy_setopt(curl, CURLOPT_URL, fullUrl.c_str());

    // ✅ TLS (set ONCE, clean)
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

    // ✅ Use CAPATH only (directory trust)
    curl_easy_setopt(curl, CURLOPT_CAPATH, "/usr/ssl/certs");

    std::cout << "[Curl TLS] Using CApath=/usr/ssl/certs" << std::endl;

    // ✅ Optional mTLS — only when cert and key paths are populated
    if (tlsContext &&
        !tlsContext->getClientCert().empty() &&
        !tlsContext->getClientKey().empty()) {
        curl_easy_setopt(curl, CURLOPT_SSLCERT,
            tlsContext->getClientCert().c_str());

        curl_easy_setopt(curl, CURLOPT_SSLKEY,
            tlsContext->getClientKey().c_str());

        curl_easy_setopt(curl, CURLOPT_SSLKEYTYPE, "PEM");
    }

    // ✅ Response handling
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK) {
        std::cerr << "[Curl ERROR] " << curl_easy_strerror(res) << std::endl;
        curl_easy_cleanup(curl);
        throw std::runtime_error("CURL GET failed");
    }

    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);

    std::cout << "[HTTP] status=" << httpCode << std::endl;

    curl_easy_cleanup(curl);

    return response;
}


// ============================================================
// POST request (for /simpleenroll, /reenroll)
// ============================================================

ByteBuffer CurlHttpClient::post(const std::string& url,
                                const ByteBuffer& body,
                                const Headers& headers)
{
    std::cout << "[Curl] POST: " << url << std::endl;

    CURL* curl = curl_easy_init();
    if (!curl) {
        throw std::runtime_error("Failed to init CURL");
    }

    ByteBuffer response;

    std::string fullUrl = "https://provisioning.local:8443" + url;

    curl_easy_setopt(curl, CURLOPT_URL, fullUrl.c_str());

    // ✅ TLS configuration
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);


    if (tlsContext &&
        !tlsContext->getClientCert().empty() &&
        !tlsContext->getClientKey().empty()) {
        curl_easy_setopt(curl, CURLOPT_SSLCERT,
            tlsContext->getClientCert().c_str());

        curl_easy_setopt(curl, CURLOPT_SSLKEY,
            tlsContext->getClientKey().c_str());

        curl_easy_setopt(curl, CURLOPT_SSLKEYTYPE, "PEM");   // ✅ REQUIRED
    }

    // ✅ ALWAYS set trust store (this was missing!)
    curl_easy_setopt(curl, CURLOPT_CAPATH, "/usr/ssl/certs");

    // ✅ safety
    curl_easy_setopt(curl, CURLOPT_CAINFO, nullptr);

    // ✅ POST binary-safe body
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.data());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, body.size());

    // ✅ Headers (important for EST)
    struct curl_slist* curlHeaders = nullptr;
    for (const auto& h : headers) {
        std::string entry = h.first + ": " + h.second;
        curlHeaders = curl_slist_append(curlHeaders, entry.c_str());
    }

    // ✅ Default EST header if none provided
    if (!curlHeaders) {
        curlHeaders = curl_slist_append(curlHeaders,
                                       "Content-Type: application/pkcs10");
    }

    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, curlHeaders);

    // ✅ Response handling
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    // ✅ Verbose debug
    curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);


    // ✅ FINAL TLS CONFIG (must be last)
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

    curl_easy_setopt(curl, CURLOPT_CAPATH, "/usr/ssl/certs");
    curl_easy_setopt(curl, CURLOPT_CAINFO, "/usr/ssl/certs/root_ca.crt");

    std::cout << "[Curl FINAL] CApath = /usr/ssl/certs" << std::endl;


    g_deviceSerial.clear();

    curl_easy_setopt(
        curl,
        CURLOPT_HEADERFUNCTION,
        headerCallback);

    curl_easy_setopt(
        curl,
        CURLOPT_HEADERDATA,
        nullptr);


    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK) {
        std::cerr << "[Curl ERROR] " << curl_easy_strerror(res) << std::endl;
        curl_slist_free_all(curlHeaders);
        curl_easy_cleanup(curl);
        throw std::runtime_error("CURL POST failed");
    }

    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);

    std::cout << "[HTTP] status=" << httpCode << std::endl;


    if (!g_deviceSerial.empty())
    {
        std::ofstream serialFile(
            "/etc/ssl/device/device.serial");

        if (serialFile)
        {
            serialFile << g_deviceSerial;

            std::cout
                << "[DeviceSerial] Saved: "
                << g_deviceSerial
                << std::endl;
        }
        else
        {
            std::cerr
                << "[DeviceSerial] Failed to save"
                << std::endl;
        }
    }


    curl_slist_free_all(curlHeaders);
    curl_easy_cleanup(curl);

    return response;
}

void CurlHttpClient::setTlsContext(std::shared_ptr<ITLSContextProvider> ctx) {
    tlsContext = ctx;
}



