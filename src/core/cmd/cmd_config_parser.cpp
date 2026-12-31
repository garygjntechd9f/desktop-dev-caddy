#include "cmd/cmd_config_parser.h"
#include "cmd/cmd_def_config.h"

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
    if(!item.is_number_integer())
        return std::nullopt;

    return item.template get<int32_t>();        
}

template<>
static std::optional<int64_t> GetFld<int64_t>(const nlohmann::json& item)
{
    if(!item.is_number_integer())
        return std::nullopt;

    return item.template get<int64_t>();        
}

template<>
static std::optional<float> GetFld<float>(const nlohmann::json& item)
{
    if(!item.is_number_float())
        return std::nullopt;

    return item.template get<float>();        
}

template<>
static std::optional<double> GetFld<double>(const nlohmann::json& item)
{
    if(!item.is_number_float())
        return std::nullopt;

    return item.template get<double>();        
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
    auto result = GetFld<std::string>(item);
    return result.has_value() ? std::make_optional(std::filesystem::path(result.value())) : std::nullopt;     
}



template<typename T>
std::optional<std::pair<CmdValue, CmdValue>> GetRangeFld(const nlohmann::json& range_item)
{
    if (!range_item.contains(CT_min) || !range_item.contains(CT_max))
        return std::nullopt;

    const auto min_val = GetFld<T>(range_item.at(CT_min));
    const auto max_val = GetFld<T>(range_item.at(CT_max));

    if (!min_val || !max_val)
        return std::nullopt;

     return std::pair<CmdValue, CmdValue>{*min_val, *max_val};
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
    if(!data.contains(CT_parents) || !data.at(CT_parents).is_array())
        return std::nullopt;

    auto head = std::make_optional<CmdDefHead<CmdDefItemCategory::cmd>>();
    for (auto &parent_item : data.at(CT_parents))
    {
        const auto parent = GetFld<std::string>(parent_item);
        if (!parent.has_value() || parent->empty())
            continue;
        head->parents.emplace_back(parent.value());
    }

    return head;
}

template <>
std::optional<CmdDefHead<CmdDefItemCategory::option>> GetHead<CmdDefItemCategory::option>(const nlohmann::json &data)
{
    // required
    if (!data.contains(CT_required))
        return std::nullopt;

    auto head = std::make_optional<CmdDefHead<CmdDefItemCategory::option>>();
    const auto required = GetFld<bool>(data.at(CT_required));
    if (required)
        head->required = required.value();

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
        if (!name.has_value() || name->empty())
            continue;
        body->names.emplace_back(name.value());
    }

    // desc
    if (data.contains(CT_desc))
    {
        const auto desc = GetFld<std::string>(data.at(CT_desc));
        if(desc)
            body->desc = desc.value();
    }

    if(data.contains(CT_parameters) && data.at(CT_parameters).is_array())
    {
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
        if (!name.has_value() || name->empty())
            continue;
        body->names.emplace_back(name.value());
    }

    // domain
    if (!data.contains(CT_domain))
        return std::nullopt;

    const auto &domain_item = data.at(CT_domain);
    const auto type = GetFld<std::string>(domain_item.at(CT_type));
    if (!type.has_value() || type->empty())
        return std::nullopt;

    if (type == "bool")
    {
        body->domain.type = CmdValueType::Bool;
        if (domain_item.contains(CT_default))
        {
            body->domain.defaultVal = GetFld<bool>(domain_item.at(CT_default));
        }
    }
    else if (type == "int" || type == "int32")
    {
        body->domain.type = CmdValueType::Int32;
        if (domain_item.contains(CT_default))
        {
            body->domain.defaultVal = GetFld<int32_t>(domain_item.at(CT_default));
        }

        if (domain_item.contains(CT_range))
        {
            body->domain.range = GetRangeFld<int32_t>(domain_item.at(CT_range));
        }
    }
    else if (type == "int64")
    {
        body->domain.type = CmdValueType::Int64;
        if (domain_item.contains(CT_default))
        {
            body->domain.defaultVal = GetFld<int64_t>(domain_item.at(CT_default));
        }
        if (domain_item.contains(CT_range))
        {
            body->domain.range = GetRangeFld<int64_t>(domain_item.at(CT_range));
        }
    }
    else if (type == "float")
    {
        body->domain.type = CmdValueType::Float;
        if (domain_item.contains(CT_default))
        {
            body->domain.defaultVal = GetFld<float>(domain_item.at(CT_default));
        }
        if (domain_item.contains(CT_range))
        {
            body->domain.range = GetRangeFld<float>(domain_item.at(CT_range));
        }
    }
    else if (type == "double")
    {
        body->domain.type = CmdValueType::Double;
        if (domain_item.contains(CT_default))
        {
            body->domain.defaultVal = GetFld<double>(domain_item.at(CT_default));
        }
        if (domain_item.contains(CT_range))
        {
            body->domain.range = GetRangeFld<double>(domain_item.at(CT_range));
        }
    }
    else if (type == "string")
    {
        body->domain.type = CmdValueType::String;
        if (domain_item.contains(CT_default))
        {
            body->domain.defaultVal = GetFld<std::string>(domain_item.at(CT_default));
        }
    }
    else if (type == "path")
    {
        body->domain.type = CmdValueType::Path;
        if (domain_item.contains(CT_default))
        {
            body->domain.defaultVal = GetFld<std::filesystem::path>(domain_item.at(CT_default));
        }
    }
    else
    {
        return std::nullopt;
    }

    return body;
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

    return result;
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
        if(!payload)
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
    else
    {
        return std::nullopt;
    }

    return cmd_def_item;
}

std::optional<CmdDefItem> cmdConfigParser::Run(const nlohmann::json& data)
{
    return GetItem(data);
}