#pragma once

#include <optional>
#include <string>

enum class JsonType
{
    Indent,
    Oneline
};

std::optional<std::string> FormatJson(const std::string& json_txt, JsonType type);