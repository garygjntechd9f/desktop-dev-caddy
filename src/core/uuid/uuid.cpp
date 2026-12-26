#include "uuid.h"
#include <array>
#include <cstddef>
#include <random>

std::string GenerateUuidV4()
{
    thread_local std::random_device random;
    std::uniform_int_distribution<unsigned int> random_byte(0, 255);

    std::array<unsigned int, 16> bytes{};
    for(auto& byte : bytes)
    {
        byte = random_byte(random);
    }

    bytes[6] = (bytes[6] & 0x0F) | 0x40;  // 版本位设为 0100
    bytes[8] = (bytes[8] & 0x3F) | 0x80;  // 变体位设为 10

    constexpr char hex[] = "0123456789abcdef";
    std::string uuid;
    uuid.reserve(36);

    for (std::size_t i = 0; i < bytes.size(); ++i)
    {
        if (i == 4 || i == 6 || i == 8 || i == 10)
        {
            uuid.push_back('-');
        }
        const auto byte = bytes[i];
        uuid.push_back(hex[byte >> 4]);
        uuid.push_back(hex[byte & 0x0F]);
    }

    return uuid;
}