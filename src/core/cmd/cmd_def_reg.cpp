#include "cmd/cmd_def_reg.h"
#include "cmd/cmd_config_parser.h"
#include "cmd/cmd_def_config.h"

#include <unordered_map>
#include <unordered_set>
#include <string_view>

class CmdDefItemRepo
{
public:
    bool HasValidHierarchy() const;
    bool Add(const CmdDefItem& item);
    void Remove(const std::string& id);
    const CmdDefItem* Get(const std::string& id) const;
    std::vector<const CmdDefItem*> GetGrp() const;

private:
    std::unordered_map<std::string, CmdDefItem> m_cmd_map;
};

bool CmdDefItemRepo::HasValidHierarchy() const
{
    return !GetGrp().empty();
}

bool CmdDefItemRepo::Add(const CmdDefItem& item)
{
    if (!cmdConfigParser::IsValidCommand(item))
        return false;

    const auto& cmd = std::get<CmdCommandItem>(item.data);

    std::unordered_set<std::string_view> names;

    for (const auto& name : cmd.body.names)
    {
        if (!names.insert(name).second)
            return false;
    }

    for (const auto& entry : m_cmd_map)
    {
        const auto& sibling = std::get<CmdCommandItem>(entry.second.data);

        if (sibling.head.parent != cmd.head.parent)
            continue;

        for (const auto& name : sibling.body.names)
        {
            if (names.count(name))
                return false;
        }
    }

    return m_cmd_map.try_emplace(item.id, item).second;
}

void CmdDefItemRepo::Remove(const std::string& id)
{
    m_cmd_map.erase(id);
}

const CmdDefItem* CmdDefItemRepo::Get(const std::string& id) const
{
    auto iter = m_cmd_map.find(id);
    return iter == m_cmd_map.end() ? nullptr : &iter->second;
}

std::vector<const CmdDefItem*> CmdDefItemRepo::GetGrp() const
{
    // Resolve links after registration so children may be registered first.
    std::unordered_map<std::string, std::vector<const CmdDefItem*>> children;
    std::vector<const CmdDefItem*> ordered;
    ordered.reserve(m_cmd_map.size());

    for (const auto& [id, item] : m_cmd_map)
    {
        const auto& parent = std::get<CmdCommandItem>(item.data).head.parent;
        if (!parent)
            ordered.push_back(&item);
        else if (Get(*parent))
            children[*parent].push_back(&item);
        else
            return {};
    }

    if (ordered.size() != 1)
        return {};

    for (std::size_t i = 0; i < ordered.size(); ++i)
    {
        const auto it = children.find(ordered[i]->id);
        if (it != children.end())
            ordered.insert(ordered.end(), it->second.begin(), it->second.end());
    }

    // With one parent per child, a cycle is unreachable from the root.
    if (ordered.size() != m_cmd_map.size())
        return {};
    return ordered;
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

        auto pending = GetCmdDefItemRepo();

        for(const auto& cmd : data_grp)
        {
            auto item = cmdConfigParser::Run(cmd);
            if (!item || !pending.Add(*item))
                return false;
        }

        if (!pending.HasValidHierarchy())
            return false;

        GetCmdDefItemRepo() = std::move(pending);

        return true;
    }();
}
