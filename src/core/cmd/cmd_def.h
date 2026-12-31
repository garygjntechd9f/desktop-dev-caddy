#pragma once

#include<cstddef>
#include<cstdint>
#include<string>
#include<utility>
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

struct CmdDefItem;

enum class CmdDefItemCategory
{
    cmd,
    option,
};

template<CmdDefItemCategory C>
struct CmdDefHead;

template<CmdDefItemCategory C>
struct CmdDefBody;

template<CmdDefItemCategory C>
struct CmdDefPayload
{
    static constexpr CmdDefItemCategory category = C;
    CmdDefHead<C> head;
    CmdDefBody<C> body;
};

template<>
struct CmdDefHead<CmdDefItemCategory::option>
{
    std::optional<bool> required;
};

template<>
struct CmdDefBody<CmdDefItemCategory::option>
{
    std::vector<std::string> names;
    CmdDomain domain{};
};

using CmdOptionItem = CmdDefPayload<CmdDefItemCategory::option>;

template<>
struct CmdDefHead<CmdDefItemCategory::cmd>
{
    std::vector<std::string> parents;
};

template<>
struct CmdDefBody<CmdDefItemCategory::cmd>
{
    std::vector<std::string> names;
    std::string desc;
    std::vector<CmdDefItem> parameters;
};

using CmdCommandItem = CmdDefPayload<CmdDefItemCategory::cmd>;

struct CmdDefItem
{
    std::string id;
    std::variant<
        CmdDefPayload<CmdDefItemCategory::cmd>,
        CmdDefPayload<CmdDefItemCategory::option>
    > data;

    CmdDefItemCategory Category() const
    {
        return std::visit([](const auto &item)
                          { return item.category; },
                          data);
    }
};