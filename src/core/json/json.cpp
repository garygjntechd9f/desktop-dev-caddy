#include "json.h"

#include <iostream>
#include <nlohmann/json.hpp>

template<JsonType>
nlohmann::json FormatJson(const nlohmann::json& json_value)
{
    return std::string();
}

template<>
nlohmann::json FormatJson<JsonType::Indent>(const nlohmann::json& json_value)
{
    return json_value.dump(4);
}

template<>
nlohmann::json FormatJson<JsonType::Oneline>(const nlohmann::json& json_value)
{
    return json_value.dump();
}

std::optional<std::string> FormatJson(const std::string& json_txt, JsonType type)
{
    nlohmann::json json_value;
    try
    {
        json_value = nlohmann::json::parse(json_txt);
    }
    catch(const nlohmann::json::exception& e)
    {
        std::cerr << e.what() << '\n';
        return std::nullopt;
    }
    
    switch (type)
    {
    case JsonType::Indent:
        {
            return FormatJson<JsonType::Indent>(json_value);
        }
    case JsonType::Oneline:
        {
            return FormatJson<JsonType::Oneline>(json_value);
        }
    default:
        return std::nullopt;
    }
}
