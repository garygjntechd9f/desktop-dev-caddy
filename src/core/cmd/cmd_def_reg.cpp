#include "cmd/cmd_def.h"
#include <nlohmann/json.hpp>
#include <unordered_map>
#include <set>

#include "cmd/cmd_config_parser.h"
#include "cmd/cmd_def_config.h"

struct CmdDefRelation
{
    std::string id;
    std::set<std::string> parents;
    std::set<std::string> children;
};

class CmdDefRepo
{
public:
    bool Add(const CmdDef& def);
    void Remove(const std::string& id);
    const CmdDef* Get(const std::string& id) const;
    std::vector<const CmdDef*> GetGrp() const;

private:
    std::unordered_map<std::string, CmdDefRelation> m_cmd_relation;
    std::unordered_map<std::string, CmdDef> m_cmd_map;
};

bool CmdDefRepo::Add(const CmdDef &def)
{
    if(def.id.empty() || Get(def.id))
        return false;

    m_cmd_map.emplace(def.id, def);

    auto iter = m_cmd_relation.find(def.id);
    if (iter == m_cmd_relation.end())
    {
        CmdDefRelation relation;
        relation.id = def.id;
        relation.parents = std::set<std::string>(def.parents.begin(), def.parents.end());
        m_cmd_relation.emplace(def.id, std::move(relation));
    }
    else
    {
        iter->second.parents = std::set<std::string>(def.parents.begin(), def.parents.end());
    }

    for (auto &parent : def.parents)
    {
        m_cmd_relation[parent].children.emplace(def.id);
    }

    return true;
}

void CmdDefRepo::Remove(const std::string &id)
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

const CmdDef* CmdDefRepo::Get(const std::string &id) const
{
    auto iter = m_cmd_map.find(id);
    return iter==m_cmd_map.end() ? nullptr : &iter->second;
}

std::vector<const CmdDef*> CmdDefRepo::GetGrp() const
{
    std::vector<const CmdDef*> result;
    for(auto& [id, def] : m_cmd_map)
    {
        result.emplace_back(&def);
    }

    return result;
}

static CmdDefRepo& GetRepo()
{
    static CmdDefRepo s_repo;
    return s_repo;
}

bool RegCmdDef(const CmdDef& def)
{
    return GetRepo().Add(def);
}

void UnRegeCmdDef(const std::string& id)
{
    return GetRepo().Remove(id);
}

const CmdDef* GetCmdDef(const std::string& id)
{
    return GetRepo().Get(id);
}

std::vector<const CmdDef*> GetCmdDefGrp()
{
    return GetRepo().GetGrp();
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
            std::optional<CmdDef> def = cmdConfigParser()(cmd);
            if(!def)
                continue;

            RegCmdDef(*def);
        }

        return true;
    }();
}
