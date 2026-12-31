#include "cmd/cmd_def.h"
#include <nlohmann/json.hpp>
#include <unordered_map>
#include <set>

#include "cmd/cmd_config_parser.h"
#include "cmd/cmd_def_config.h"

struct CmdDefItemRelation
{
    std::string id;
    std::set<std::string> parents;
    std::set<std::string> children;
};

class CmdDefItemRepo
{
public:
    bool Add(const CmdDefItem& item);
    void Remove(const std::string& id);
    const CmdDefItem* Get(const std::string& id) const;
    std::vector<const CmdDefItem*> GetGrp() const;

private:
    std::unordered_map<std::string, CmdDefItemRelation> m_cmd_relation;
    std::unordered_map<std::string, CmdDefItem> m_cmd_map;
};

bool CmdDefItemRepo::Add(const CmdDefItem &item)
{
    if(item.Category() != CmdDefItemCategory::cmd)
        return false;

    if(item.id.empty() || Get(item.id))
        return false;

    m_cmd_map.emplace(item.id, item);

    const auto &head = std::get<CmdDefPayload<CmdDefItemCategory::cmd>>(item.data).head;

    auto iter = m_cmd_relation.find(item.id);
    if (iter == m_cmd_relation.end())
    {
        CmdDefItemRelation relation;
        relation.id = item.id;
        relation.parents = std::set<std::string>(head.parents.begin(), head.parents.end());
        m_cmd_relation.emplace(item.id, std::move(relation));
    }
    else
    {
        iter->second.parents = std::set<std::string>(head.parents.begin(), head.parents.end());
    }

    for (auto &parent : head.parents)
    {
        m_cmd_relation[parent].children.emplace(item.id);
    }

    return true;
}

void CmdDefItemRepo::Remove(const std::string &id)
{
    auto cmd_def = Get(id);
    if(!cmd_def)
        return;

    auto& relation= m_cmd_relation.at(id);
    for(auto& child : relation.children)
    {
        auto& child_relation = m_cmd_relation.at(child);
        child_relation.parents.erase(id);

        if(child_relation.parents.empty() && child_relation.children.empty() && !Get(child))
            m_cmd_relation.erase(child);
    }
    for(auto& parent : relation.parents)
    {
        auto& parent_relation = m_cmd_relation.at(parent);
        parent_relation.children.erase(id);

        if(parent_relation.parents.empty() && parent_relation.children.empty() && !Get(parent))
            m_cmd_relation.erase(parent);
    }

    m_cmd_relation.erase(id);
    m_cmd_map.erase(id);
}

const CmdDefItem* CmdDefItemRepo::Get(const std::string &id) const
{
    auto iter = m_cmd_map.find(id);
    return iter==m_cmd_map.end() ? nullptr : &iter->second;
}

std::vector<const CmdDefItem*> CmdDefItemRepo::GetGrp() const
{
    std::vector<const CmdDefItem*> result;
    for(auto& [id, def] : m_cmd_map)
    {
        result.emplace_back(&def);
    }

    return result;
}

static CmdDefItemRepo& GetCmdDefItemRepo()
{
    static CmdDefItemRepo s_repo;
    return s_repo;
}


bool RegCmdDefItem(const CmdDefItem& item)
{
    return GetCmdDefItemRepo().Add(item);
}

void UnRegCmdDefItem(const std::string& id)
{
    return GetCmdDefItemRepo().Remove(id);
}

const CmdDefItem* GetCmdDefItem(const std::string& id)
{
    return GetCmdDefItemRepo().Get(id);
}

std::vector<const CmdDefItem*> GetCmdDefItemGrp()
{
    return GetCmdDefItemRepo().GetGrp();
}

namespace 
{
    [[maybe_unused]] const bool registered = []
    {
        nlohmann::json data_grp;

        try
        {
            data_grp = nlohmann::json::parse(cmd_init_config);
        }
        catch(...)
        {
            return false;
        }

        if(!data_grp.is_array())
            return false;

        for(auto& cmd : data_grp)
        {
            std::optional<CmdDefItem> item = cmdConfigParser::Run(cmd);
            if(!item)
                continue;

            RegCmdDefItem(*item);
        }

        return true;
    }();
}
