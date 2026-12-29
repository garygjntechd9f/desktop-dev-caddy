#pragma once

#include<string>
#include<vector>
#include<optional>
#include<variant>
#include<filesystem>

enum class CmdValueType
{
    Bool,
    Int32,
    Int64,
    Float,
    Double,
    String,
    Path
};

using CmdValue = std::variant<bool,
    int32_t,
    int64_t,
    float,
    double,
    std::string,
    std::filesystem::path>;

template<CmdValueType T>
using CmdValueType_t = std::variant_alternative_t<
    static_cast<std::size_t>(T),
    CmdValue
>;

struct CmdDomain
{
    CmdValueType type;
    std::optional<CmdValue> defaultVal;
    std::optional<std::pair<CmdValue, CmdValue>> range;
};

struct CmdOption
{
    std::string id;
    std::vector<std::string> names;
    CmdDomain domain;
    std::optional<bool> required;
};

struct CmdDef
{
    std::string id;
    std::vector<std::string> names;
    std::string desc;
    std::vector<std::string> parents;
    std::vector<CmdOption> options;
};