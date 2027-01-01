#include "cmd/cmd_config_parser.h"
#include "cmd/cmd_def_config.h"
#include <limits>
#include <unordered_set>
#include <cctype>
#include <algorithm>
#include <cmath>
#include <string_view>
#include <unordered_map>

static bool IsFiniteValue(const CmdValue& value)
{
    if (const auto* f = std::get_if<float>(&value))
        return std::isfinite(*f);

    if (const auto* d = std::get_if<double>(&value))
        return std::isfinite(*d);

    return true;
}

static bool IsValidPath(const std::filesystem::path& path)
{
    using Path = std::filesystem::path;

    const auto& native = path.native();

    return !native.empty() &&
           native.find(Path::value_type{}) ==
               Path::string_type::npos;
}

static bool IsValidName(std::string_view name)
{
    if (name.empty())
        return false;

    if (std::isspace(static_cast<unsigned char>(name.front())) ||
        std::isspace(static_cast<unsigned char>(name.back())))
        return false;

    for (const unsigned char ch : name)
    {
        if (std::iscntrl(ch))
            return false;
    }

    return true;
}

static bool IsValidSubcommandName(std::string_view name)
{
    return IsValidName(name) && name.front() != '-';
}

static bool IsValidOptionName(std::string_view name)
{
    if (!IsValidName(name))
        return false;

    if (name.size() == 2 && name[0] == '-')
    {
        return std::isalnum(static_cast<unsigned char>(name[1]));
    }

    if (name.size() < 3 || name[0] != '-' || name[1] != '-')
        return false;

    name.remove_prefix(2);

    if (!std::isalnum(static_cast<unsigned char>(name.front())))
        return false;

    for (const unsigned char ch : name)
    {
        if (!std::isalnum(ch) && ch != '-' && ch != '_')
            return false;
    }

    return true;
}

static bool IsValidOptionGroupName(std::string_view name)
{
    return IsValidName(name);
}

template<typename T>
static std::optional<T> GetIntegerFld(
    const nlohmann::json& item)
{
    using Limits = std::numeric_limits<T>;

    if (item.is_number_unsigned())
    {
        const auto value = item.get<std::uint64_t>();

        if (value > static_cast<std::uint64_t>((Limits::max)()))
            return std::nullopt;

        return static_cast<T>(value);
    }

    if (item.is_number_integer())
    {
        const auto value = item.get<std::int64_t>();

        if (value < (Limits::min)() ||
            value > (Limits::max)())
            return std::nullopt;

        return static_cast<T>(value);
    }

    return std::nullopt;
}

template<typename T>
static std::optional<T> GetFld(const nlohmann::json& item)
{
    return std::nullopt;
}

template<>
static std::optional<bool> GetFld<bool>(const nlohmann::json& item)
{
    if(!item.is_boolean())
        return std::nullopt;
    return item.template get<bool>();
}

template<>
static std::optional<int32_t> GetFld<int32_t>(const nlohmann::json& item)
{
    return GetIntegerFld<int32_t>(item);
}

template<>
static std::optional<int64_t> GetFld<int64_t>(const nlohmann::json& item)
{
    return GetIntegerFld<int64_t>(item);
}

template<>
static std::optional<float> GetFld<float>(const nlohmann::json& item)
{
    if (!item.is_number_float())
        return std::nullopt;

    const auto value = item.get<double>();

    if (!std::isfinite(value) ||
        value < (std::numeric_limits<float>::lowest)() ||
        value > (std::numeric_limits<float>::max)())
    {
        return std::nullopt;
    }

    const auto result = static_cast<float>(value);

    if (value != 0.0 && result == 0.0f)
        return std::nullopt;

    return result;
}

template<>
static std::optional<double> GetFld<double>(const nlohmann::json& item)
{
    if(!item.is_number_float())
        return std::nullopt;

    const auto value = item.get<double>();

    if (!std::isfinite(value))
        return std::nullopt;

    return value;
}

template<>
static std::optional<std::string> GetFld<std::string>(const nlohmann::json& item)
{
    if(!item.is_string())
        return std::nullopt;
    return item.template get<std::string>();
}

template<>
static std::optional<std::filesystem::path> GetFld<std::filesystem::path>(const nlohmann::json& item)
{
    if(!item.is_string())
        return std::nullopt;
    return std::filesystem::u8path(item.get<std::string>());
}

template<typename T, typename Result = T>
std::optional<std::pair<Result, Result>> GetRangeFld(const nlohmann::json& range_item)
{
    if (!range_item.contains(CT_min) || !range_item.contains(CT_max))
        return std::nullopt;

    const auto min_val = GetFld<T>(range_item.at(CT_min));
    const auto max_val = GetFld<T>(range_item.at(CT_max));

    if (!min_val || !max_val)
        return std::nullopt;

     return std::pair<Result, Result>{*min_val, *max_val};
}

static std::optional<CmdDefItem> GetItem(const nlohmann::json& data);

template<CmdDefItemCategory C>
std::optional<CmdDefHead<C>> GetHead(const nlohmann::json& data)
{
    return std::nullopt;
}

template<>
std::optional<CmdDefHead<CmdDefItemCategory::cmd>> GetHead<CmdDefItemCategory::cmd>(const nlohmann::json& data)
{
    if (!data.contains(CT_parent) || data.contains("parents"))
        return std::nullopt;

    CmdDefHead<CmdDefItemCategory::cmd> head;
    const auto& parent = data.at(CT_parent);
    if (!parent.is_null())
    {
        head.parent = GetFld<std::string>(parent);
        if (!head.parent)
            return std::nullopt;
    }

    return head;
}

template <>
std::optional<CmdDefHead<CmdDefItemCategory::option>> GetHead<CmdDefItemCategory::option>(const nlohmann::json &data)
{
    // required
    if (!data.is_object())
        return std::nullopt;

    if (data.contains(CT_require_option))
        return std::nullopt;

    auto head = std::make_optional<CmdDefHead<CmdDefItemCategory::option>>();

    if (data.contains(CT_required))
    {
        auto required = GetFld<bool>(data.at(CT_required));
        if (!required)
            return std::nullopt;

        head->required = *required;
    }

    return head;
}

template <>
std::optional<CmdDefHead<CmdDefItemCategory::option_group>> GetHead<CmdDefItemCategory::option_group>(const nlohmann::json &data)
{
    // required
    if (!data.contains(CT_require_option))
        return std::nullopt;

    if (data.contains(CT_required))
        return std::nullopt;

    auto head = std::make_optional<CmdDefHead<CmdDefItemCategory::option_group>>();
    if(data.at(CT_require_option).is_number_integer())
    {
        const auto require_option = GetFld<int>(data.at(CT_require_option));
        if (!require_option)
            return std::nullopt;
        head->require_option = *require_option;
    }
    else if(data.at(CT_require_option).is_object())
    {
        const auto require_option = GetRangeFld<int>(data.at(CT_require_option));
        if (!require_option)
            return std::nullopt;

        head->require_option = *require_option;
    }
    else
    {
        return std::nullopt;
    }

    return head;
}

template<CmdDefItemCategory C>
std::optional<CmdDefBody<C>> GetBody(const nlohmann::json& data)
{
    return std::nullopt;
}

template<>
std::optional<CmdDefBody<CmdDefItemCategory::cmd>> GetBody<CmdDefItemCategory::cmd>(const nlohmann::json& data)
{
    auto body = std::make_optional<CmdDefBody<CmdDefItemCategory::cmd>>();

    // names
    if(!data.contains(CT_names) || !data.at(CT_names).is_array())
        return std::nullopt;
    for (auto &name_item : data.at(CT_names))
    {
        const auto name = GetFld<std::string>(name_item);
        if (!name.has_value())
            return std::nullopt;
        body->names.emplace_back(name.value());
    }

    // desc
    if (data.contains(CT_desc))
    {
        const auto desc = GetFld<std::string>(data.at(CT_desc));
        if(desc)
            body->desc = desc.value();
    }

    // parameters
    if(data.contains(CT_parameters))
    {
        const auto& parameters = data.at(CT_parameters);

         if (!parameters.is_array())
            return std::nullopt;

        for(auto& param_item : data.at(CT_parameters))
        {
            auto param = GetItem(param_item);
            if(!param)
                return std::nullopt;
            body->parameters.emplace_back(std::move(*param));
        }
    }

    return body;
}

template<>
std::optional<CmdDefBody<CmdDefItemCategory::option>> GetBody<CmdDefItemCategory::option>(const nlohmann::json& data)
{
    auto body = std::make_optional<CmdDefBody<CmdDefItemCategory::option>>();

    // names
    if(!data.contains(CT_names) || !data.at(CT_names).is_array())
        return std::nullopt;
    for (auto &name_item : data.at(CT_names))
    {
        const auto name = GetFld<std::string>(name_item);
        if (!name.has_value())
            return std::nullopt;
        body->names.emplace_back(name.value());
    }

    // domain
    if (!data.contains(CT_domain))
        return std::nullopt;
    const auto &domain_item = data.at(CT_domain);

    if (!domain_item.is_object() ||
        !domain_item.contains(CT_type))
        return std::nullopt;
    const auto type = GetFld<std::string>(domain_item.at(CT_type));
    if (!type.has_value() || type->empty())
        return std::nullopt;

    if (type == "bool")
    {
        body->domain.type = CmdValueType::Bool;
        if (domain_item.contains(CT_default))
        {
            auto default_val = GetFld<bool>(domain_item.at(CT_default));
            if(!default_val)
                return std::nullopt;
            body->domain.defaultVal = default_val;
        }
    }
    else if (type == "int" || type == "int32")
    {
        body->domain.type = CmdValueType::Int32;
        if (domain_item.contains(CT_default))
        {
            auto default_val = GetFld<int32_t>(domain_item.at(CT_default));
            if(!default_val)
                return std::nullopt;
            body->domain.defaultVal = default_val;
        }

        if (domain_item.contains(CT_range))
        {
            auto range = GetRangeFld<int32_t, CmdValue>(domain_item.at(CT_range));
            if (!range || range->first > range->second)
                return std::nullopt;

            body->domain.range = std::move(*range);
        }
    }
    else if (type == "int64")
    {
        body->domain.type = CmdValueType::Int64;
        if (domain_item.contains(CT_default))
        {
            auto default_val = GetFld<int64_t>(domain_item.at(CT_default));
            if(!default_val)
                return std::nullopt;
            body->domain.defaultVal = default_val;
        }
        if (domain_item.contains(CT_range))
        {
            auto range = GetRangeFld<int64_t, CmdValue>(domain_item.at(CT_range));
            if (!range || range->first > range->second)
                return std::nullopt;

            body->domain.range = std::move(*range);
        }
    }
    else if (type == "float")
    {
        body->domain.type = CmdValueType::Float;
        if (domain_item.contains(CT_default))
        {
            auto default_val = GetFld<float>(domain_item.at(CT_default));
            if(!default_val)
                return std::nullopt;
            body->domain.defaultVal = default_val;
        }
        if (domain_item.contains(CT_range))
        {
            auto range = GetRangeFld<float, CmdValue>(domain_item.at(CT_range));
            if (!range || range->first > range->second)
                return std::nullopt;

            body->domain.range = std::move(*range);
        }
    }
    else if (type == "double")
    {
        body->domain.type = CmdValueType::Double;
        if (domain_item.contains(CT_default))
        {
            auto default_val = GetFld<double>(domain_item.at(CT_default));
            if(!default_val)
                return std::nullopt;
            body->domain.defaultVal = default_val;
        }
        if (domain_item.contains(CT_range))
        {
            auto range = GetRangeFld<double, CmdValue>(domain_item.at(CT_range));
            if (!range || range->first > range->second)
                return std::nullopt;

            body->domain.range = std::move(*range);
        }
    }
    else if (type == "string")
    {
        body->domain.type = CmdValueType::String;
        if (domain_item.contains(CT_default))
        {
            auto default_val = GetFld<std::string>(domain_item.at(CT_default));
            if(!default_val)
                return std::nullopt;
            body->domain.defaultVal = default_val;
        }
    }
    else if (type == "path")
    {
        body->domain.type = CmdValueType::Path;
        if (domain_item.contains(CT_default))
        {
            auto default_val = GetFld<std::filesystem::path>(domain_item.at(CT_default));
            if(!default_val)
                return std::nullopt;
            body->domain.defaultVal = default_val;
        }
    }
    else
    {
        return std::nullopt;
    }

    if (domain_item.contains(CT_range) && !SupportsRange(body->domain.type))
    {
        return std::nullopt;
    }

    return body;
}

template<>
std::optional<CmdDefBody<CmdDefItemCategory::option_group>> GetBody<CmdDefItemCategory::option_group>(const nlohmann::json& data)
{
    auto body = std::make_optional<CmdDefBody<CmdDefItemCategory::option_group>>();

    // names
    if(!data.contains(CT_name))
        return std::nullopt;
    const auto name = GetFld<std::string>(data.at(CT_name));
    if (!name || name->empty())
        return std::nullopt;
    body->name = *name;

    // options
    if(!data.contains(CT_options) || !data.at(CT_options).is_array())
        return std::nullopt;
    for(auto& item : data.at(CT_options))
    {
        auto option = GetItem(item);
        if(!option || option->Category() != CmdDefItemCategory::option)
            return std::nullopt;
        body->options.emplace_back(std::move(*option));
    }

    return body;
}

template<CmdDefItemCategory C>
bool Validate(const CmdDefPayload<C>& payload)
{
    return false;
}

template<>
bool Validate(const CmdDefPayload<CmdDefItemCategory::cmd>& payload)
{
    std::unordered_set<std::string> names{"-h", "--help"};

    std::unordered_map<char, const CmdOptionItem*> singleLetterNames;

    if (!payload.head.parent)
    {
        names.insert("-v");
        names.insert("--v");
        names.insert("--version");
    }

    const auto &commandNames = payload.body.names;
    const auto validName = payload.head.parent ? IsValidSubcommandName : IsValidName;
    if (commandNames.empty() || !std::all_of(commandNames.begin(), commandNames.end(), validName))
        return false;

    auto checkOption = [&](const CmdDefItem &item)
    {
        const auto *option = std::get_if<CmdOptionItem>(&item.data);

        if (!option)
            return false;

        for (const auto &name : option->body.names)
        {
            if (!names.insert(name).second)
                return false;

            if (name.size() == 2 || (name.size() == 3 && name[1] == '-'))
            {
                auto [owner, inserted] = singleLetterNames.emplace(name.back(), option);
                if (!inserted && owner->second != option)
                    return false;
            }
        }

        return true;
    };

    std::unordered_set<std::string> groupNames;

    for (const auto& param : payload.body.parameters)
    {
        if (param.Category() == CmdDefItemCategory::option)
        {
            if (!checkOption(param))
                return false;
        }
        else if (param.Category() == CmdDefItemCategory::option_group)
        {
            const auto& group = std::get<CmdOptionGroupItem>(param.data);

            if (!groupNames.insert(group.body.name).second)
                return false;

            for (const auto& option : group.body.options)
            {
                if (!checkOption(option))
                    return false;
            }
        }
        else
        {
            return false;
        }
    }

    return true;
}

template<>
bool Validate(const CmdDefPayload<CmdDefItemCategory::option>& payload)
{
    const auto& names = payload.body.names;
    if (names.empty() || !std::all_of(names.begin(), names.end(), IsValidOptionName))
        return false;

    const auto &domain = payload.body.domain;

    if (domain.range &&
        (!SupportsRange(domain.type) ||
         !IsFiniteValue(domain.range->first) ||
         !IsFiniteValue(domain.range->second)))
        return false;

    if (domain.defaultVal && domain.range)
    {
        const auto &value = *domain.defaultVal;
        const auto &[min, max] = *domain.range;

        if (value.index() != min.index() ||
            value.index() != max.index())
            return false;

        if (value < min || value > max)
            return false;
    }

    if (domain.defaultVal)
    {
        if (!IsFiniteValue(*domain.defaultVal))
            return false;

        if(const auto *path = std::get_if<std::filesystem::path>(&*domain.defaultVal))
        {
            if (!IsValidPath(*path))
                return false;
        }
    }

    return true;
}

template<>
bool Validate(const CmdDefPayload<CmdDefItemCategory::option_group>& payload)
{
        const auto& options = payload.body.options;

        if (!IsValidOptionGroupName(payload.body.name) || options.empty())
            return false;

        std::size_t required = 0;
        for (const auto &item : options)
        {
            const auto *option = std::get_if<CmdOptionItem>(&item.data);
            if (!option)
                return false;
            if (option->head.required.value_or(false))
                ++required;
        }

        std::size_t min = 0;
        std::size_t max = 0;

        if (const auto *n = std::get_if<int>(&payload.head.require_option))
        {
            if (*n == (std::numeric_limits<int>::min)())
                return false;

            if (*n > 0)
                min = max = static_cast<std::size_t>(*n);
            else if (*n < 0)
                max = static_cast<std::size_t>(-*n);
        }
        else
        {
            const auto [lo, hi] = std::get<std::pair<int, int>>(payload.head.require_option);

            if (lo < 0 || hi < 0)
                return false;

            if (hi != 0 && lo > hi)
                return false;

            min = static_cast<std::size_t>(lo);
            max = static_cast<std::size_t>(hi);
        }

        return min <= options.size() && (max == 0 || required <= max);
}


template<CmdDefItemCategory C>
std::optional<CmdDefPayload<C>> GetPayload(const nlohmann::json& data)
{
    if (!data.contains(CT_head) || !data.contains(CT_body))
        return std::nullopt;

    auto head = GetHead<C>(data.at(CT_head));
    if (!head)
        return std::nullopt;

    auto body = GetBody<C>(data.at(CT_body));
    if (!body)
        return std::nullopt;

    auto result = std::make_optional<CmdDefPayload<C>>();
    result->head = std::move(*head);
    result->body = std::move(*body);
    if(!Validate(*result))
        return std::nullopt;

    return result;
}

static bool IsValidCommandLink(const std::string& id, const CmdCommandItem& cmd)
{
    const auto& parent = cmd.head.parent;
    return IsValidName(id) && (!parent || (IsValidName(*parent) && *parent != id));
}

std::optional<CmdDefItem> GetItem(const nlohmann::json& data)
{
    if(!data.contains(CT_id))
        return std::nullopt;

    // id
    const auto id =  GetFld<std::string>(data.at(CT_id));
    if(!id.has_value() || id->empty())
         return std::nullopt;
    auto cmd_def_item = std::make_optional<CmdDefItem>();
    cmd_def_item->id =  id.value();

    // category
    if (!data.contains(CT_category))
        return std::nullopt;
    const auto category =  GetFld<std::string>(data.at(CT_category));
    if(!category.has_value())
         return std::nullopt;

    if(!data.contains(CT_head) || !data.contains(CT_body))
        return std::nullopt;

    if(category == "cmd")
    {
        auto payload = GetPayload<CmdDefItemCategory::cmd>(data);
        if (!payload || !IsValidCommandLink(*id, *payload))
            return std::nullopt;
        cmd_def_item->data = std::move(*payload);
    }
    else if(category == "option")
    {
        auto payload = GetPayload<CmdDefItemCategory::option>(data);
        if(!payload)
            return std::nullopt;
        cmd_def_item->data = std::move(*payload);
    }
    else if(category == "option_group")
    {
        auto payload = GetPayload<CmdDefItemCategory::option_group>(data);
        if (!payload)
            return std::nullopt;
        cmd_def_item->data = std::move(*payload);
    }
    else
    {
        return std::nullopt;
    }

    return cmd_def_item;
}

bool cmdConfigParser::IsValidCommand(const CmdDefItem& item)
{
    const auto* cmd = std::get_if<CmdCommandItem>(&item.data);

    if (!cmd || !IsValidCommandLink(item.id, *cmd) || !Validate(*cmd))
        return false;

    auto validOption = [](const CmdDefItem& member)
    {
        const auto* option = std::get_if<CmdOptionItem>(&member.data);
        if (!option || member.id.empty() || !Validate(*option))
            return false;

        const auto& domain = option->body.domain;
        const auto index = static_cast<std::size_t>(domain.type);

        if (index >= std::variant_size_v<CmdValue> ||
            (domain.defaultVal && domain.defaultVal->index() != index))
            return false;

        if (!domain.range)
            return true;

        const auto& [low, high] = *domain.range;
        return low.index() == index && high.index() == index && low <= high;
    };

    for (const auto& param : cmd->body.parameters)
    {
        if (const auto* group = std::get_if<CmdOptionGroupItem>(&param.data))
        {
            const auto& members = group->body.options;

            if (param.id.empty() || !Validate(*group))
                return false;

            if (!std::all_of(members.begin(), members.end(), validOption))
                return false;
        }
        else if (!validOption(param))
        {
            return false;
        }
    }

    return true;
}

std::optional<CmdDefItem> cmdConfigParser::Run(const nlohmann::json& data)
{
    return GetItem(data);
}
