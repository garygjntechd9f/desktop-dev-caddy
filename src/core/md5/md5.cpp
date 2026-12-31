#include "md5/md5.h"
#include <openssl/evp.h>
#include <fstream>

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

std::optional<std::string> EncodeFileMd5(const std::filesystem::path& path, Md5Type type)
{
    std::ifstream file(path, std::ios::binary);
    if(!file)
        return std::nullopt;

    using Context = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;

    Context ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if(!ctx || EVP_DigestInit_ex(ctx.get(), EVP_md5(), nullptr)!=1)
        return std::nullopt;

    char buffer[64 * 1024];

    while (file.read(buffer, sizeof buffer) || file.gcount() > 0)
    {
        if (EVP_DigestUpdate(ctx.get(), buffer, file.gcount()) != 1)
            return std::nullopt;
    }

    if(file.bad() || !file.eof())
        return std::nullopt;

    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int length = 0;

    if (EVP_DigestFinal_ex(ctx.get(), digest, &length) != 1 || length != 16)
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