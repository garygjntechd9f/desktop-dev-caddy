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

    std::pair<CmdValue, CmdValue> range;
    range.first = range_item.at(CT_min).template get<T>();
    range.second = range_item.at(CT_min).template get<T>();

    return range;
}

std::optional<CmdDef> cmdConfigParser::operator()(const nlohmann::json& data)
{
    if(!data.contains(CT_id))
        return std::nullopt;

    // id
    const auto id =  GetFld<std::string>(data.at(CT_id));
    if(!id.has_value() || id->empty())
         return std::nullopt;
    CmdDef cmd_def;
    cmd_def.id =  id.value();

    // names
    if(data.contains(CT_names) && data.at(CT_names).is_array())
    {
        for(auto& name_item : data.at(CT_names))
        {
            const auto name = GetFld<std::string>(name_item);
            if (!name.has_value() || name->empty())
                continue;
            cmd_def.names.emplace_back(name.value());
        }
    }

    // desc
    if (data.contains(CT_desc))
    {
        const auto desc = GetFld<std::string>(data.at(CT_desc));
        if(desc)
            cmd_def.desc = desc.value();
    }

    // parents
    if(data.contains(CT_parents) && data.at(CT_parents).is_array())
    {
        for(auto& parent_item : data.at(CT_parents))
        {
            const auto parent = GetFld<std::string>(parent_item);
            if (!parent.has_value() || parent->empty())
                continue;
            cmd_def.parents.emplace_back(parent.value());
        }
    }

    // options
    if (data.contains(CT_options) && data.at(CT_options).is_array())
    {
        for (auto &option_item : data.at(CT_options))
        {
            // "id"
            const auto id = GetFld<std::string>(option_item.at(CT_id));
            if (!id.has_value() || id->empty())
                continue;
            CmdOption option;
            option.id = id.value();

            // names
            if(!option_item.contains(CT_names) || !option_item.at(CT_names).is_array())
                continue;
            for (auto &name_item : option_item.at(CT_names))
            {
                const auto name = GetFld<std::string>(name_item);
                if (!name.has_value() || name->empty())
                    continue;
                option.names.emplace_back(name.value());
            }

            // domain
            if (option_item.contains(CT_domain))
            {
                const auto& domain_item = option_item.at(CT_domain);

                const auto type = GetFld<std::string>(domain_item.at(CT_type));
                if (!type.has_value() || type->empty())
                    continue;

                if (type == "bool")
                {
                    option.domain.type = CmdValueType::Bool;
                    if (domain_item.contains(CT_default))
                    {
                        option.domain.defaultVal = GetFld<bool>(domain_item.at(CT_default));
                    }
                }
                else if (type == "int" || type == "int32")
                {
                    option.domain.type = CmdValueType::Int32;
                    if (domain_item.contains(CT_default))
                    {
                        option.domain.defaultVal = GetFld<int32_t>(domain_item.at(CT_default));
                    }

                    if(domain_item.contains(CT_range))
                    {
                        option.domain.range = GetRangeFld<int32_t>(domain_item.at(CT_range));
                    }
                }
                else if (type == "int64")
                {
                    option.domain.type = CmdValueType::Int64;
                    if (domain_item.contains(CT_default))
                    {
                        option.domain.defaultVal = GetFld<int64_t>(domain_item.at(CT_default));
                    }
                    if(domain_item.contains(CT_range))
                    {
                        option.domain.range = GetRangeFld<int64_t>(domain_item.at(CT_range));
                    }
                }
                else if (type == "float")
                {
                    option.domain.type = CmdValueType::Float;
                    if (domain_item.contains(CT_default))
                    {
                        option.domain.defaultVal = GetFld<float>(domain_item.at(CT_default));
                    }
                    if(domain_item.contains(CT_range))
                    {
                        option.domain.range = GetRangeFld<float>(domain_item.at(CT_range));
                    }
                }
                else if (type == "doulle")
                {
                    option.domain.type = CmdValueType::Double;
                    if (domain_item.contains(CT_default))
                    {
                        option.domain.defaultVal = GetFld<double>(domain_item.at(CT_default));
                    }
                    if(domain_item.contains(CT_range))
                    {
                        option.domain.range = GetRangeFld<double>(domain_item.at(CT_range));
                    }
                }
                else if (type == "string")
                {
                    option.domain.type = CmdValueType::String;
                    if (domain_item.contains(CT_default))
                    {
                        option.domain.defaultVal = GetFld<std::string>(domain_item.at(CT_default));
                    }
                }
                else if (type == "path")
                {
                    option.domain.type = CmdValueType::Path;
                    if (domain_item.contains(CT_default))
                    {
                        option.domain.defaultVal = GetFld<std::filesystem::path>(domain_item.at(CT_default));
                    }
                }
                else
                {
                    continue;
                }
            }

            // required
            if (option_item.contains(CT_required))
            {
                const auto required = GetFld<bool>(option_item.at(CT_required));
                if (required)
                    option.required = required.value();
            }

            cmd_def.options.emplace_back(std::move (option));
        }
    }

    return cmd_def;
}