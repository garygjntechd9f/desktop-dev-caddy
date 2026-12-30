#include "md5/md5.h"
#include <openssl/evp.h>

std::optional<std::string> EncodeMd5(std::string_view data, Md5Type type)
{
    unsigned char digest[EVP_MAX_MD_SIZE];
    size_t length = 0;

    int err = EVP_Q_digest(nullptr, "MD5", nullptr, data.data(), data.size(), digest, &length);
    if(err !=1 || length!=16)
        return std::nullopt;

    bool upper = type == Md5Type::Upper32 || type == Md5Type::Upper16;

    const char* hex = upper ? "0123456789ABCDEF" : "0123456789abcdef";

    std::string result;
    result.reserve(32);

    for(size_t i=0; i<length;++i)
    {
        result.push_back(hex[digest[i]>>4]);
        result.push_back(hex[digest[i] & 0x0F]);
    }

    if(type == Md5Type::Lower16 || type == Md5Type::Upper16)
    {
        return result.substr(8, 16);
    }
    else
    {
        return result;
    }
}