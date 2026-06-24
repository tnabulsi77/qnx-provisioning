#include "crypto/X509Utils.h"

#include <openssl/x509.h>
#include <openssl/pem.h>
#include <openssl/bio.h>

std::string derToPem(const std::vector<unsigned char>& der)
{
    BIO* mem = BIO_new_mem_buf(der.data(), der.size());
    if (!mem) return "";

    X509* cert = d2i_X509_bio(mem, nullptr);
    BIO_free(mem);

    if (!cert) return "";

    BIO* out = BIO_new(BIO_s_mem());
    PEM_write_bio_X509(out, cert);

    BUF_MEM* bptr = nullptr;
    BIO_get_mem_ptr(out, &bptr);

    std::string pem;
    if (bptr && bptr->data && bptr->length > 0) {
        pem.assign(bptr->data, bptr->length);
    }

    BIO_free(out);
    X509_free(cert);

    return pem;
}
