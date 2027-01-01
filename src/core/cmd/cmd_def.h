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

constexpr bool SupportsRange(CmdValueType type) noexcept
{
    return type == CmdValueType::Int32 ||
           type == CmdValueType::Int64 ||
           type == CmdValueType::Float ||
           type == CmdValueType::Double;
}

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
    option_group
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

// option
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

// option_group
template<>
struct CmdDefHead<CmdDefItemCategory::option_group>
{
    std::variant<int, std::pair<int, int>> require_option;
};

template<>
struct CmdDefBody<CmdDefItemCategory::option_group>
{
    std::string name;
    std::vector<CmdDefItem> options;
};

using CmdOptionGroupItem = CmdDefPayload<CmdDefItemCategory::option_group>;

// cmd
template<>
struct CmdDefHead<CmdDefItemCategory::cmd>
{
    std::optional<std::string> parent; // Only the root command has no parent.
};

template<>
struct CmdDefBody<CmdDefItemCategory::cmd>
{
    std::vector<std::string> names;
    std::string desc;
    std::vector<CmdDefItem> parameters;
};

using CmdCommandItem = CmdDefPayload<CmdDefItemCategory::cmd>;

// CmdDefItem
struct CmdDefItem
{
    std::string id;
    std::variant<
        CmdDefPayload<CmdDefItemCategory::cmd>,
        CmdDefPayload<CmdDefItemCategory::option>,
        CmdDefPayload<CmdDefItemCategory::option_group>
    > data;

    CmdDefItemCategory Category() const
    {
        return std::visit([](const auto &item)
                          { return item.category; },
                          data);
    }
};
