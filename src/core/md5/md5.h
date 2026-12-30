#pragma once

#include <string>
#include <optional>

enum class Md5Type
{
    Lower32,
    Upper32,
    Lower16,
    Upper16
};

std::optional<std::string> EncodeMd5(std::string_view data, Md5Type type = Md5Type::Lower32);
