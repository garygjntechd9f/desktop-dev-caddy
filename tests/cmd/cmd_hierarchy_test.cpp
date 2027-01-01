#include "cmd/cmd_config_parser.h"
#include "cmd/cmd_def_reg.h"
#include <gtest/gtest.h>
#include <unordered_set>

namespace
{
using Json = nlohmann::json;

Json Command(const Json& head)
{
    return {{"id", "test_cmd"},
            {"category", "cmd"},
            {"head", head},
            {"body", {{"names", {"test"}}}}};
}

TEST(CommandParent, AcceptsExplicitRootAndSingleParent)
{
    auto root = cmdConfigParser::Run(Command({{"parent", nullptr}}));
    ASSERT_TRUE(root);
    EXPECT_FALSE(std::get<CmdCommandItem>(root->data).head.parent);

    auto child = cmdConfigParser::Run(Command({{"parent", "root"}}));
    ASSERT_TRUE(child);
    EXPECT_EQ(std::get<CmdCommandItem>(child->data).head.parent, "root");
}

TEST(CommandParent, RejectsMalformedOrAmbiguousLinks)
{
    for (const auto& head : Json::parse(R"([
        {}, {"parents":[]}, {"parents":["root"]},
        {"parent":"root","parents":["other"]},
        {"parent":[]}, {"parent":["root"]}, {"parent":["root","other"]},
        {"parent":false}, {"parent":1}, {"parent":""}, {"parent":" "},
        {"parent":"test_cmd"}
    ])"))
    {
        EXPECT_FALSE(cmdConfigParser::Run(Command(head))) << head.dump();
    }
}

class CommandHierarchy : public testing::Test
{
protected:
    bool Add(const std::string& id, std::optional<std::string> parent)
    {
        CmdCommandItem cmd;
        cmd.body.names = {id};
        cmd.head.parent = std::move(parent);
        if (!RegCmdDefItem(CmdDefItem{id, std::move(cmd)}))
            return false;
        added.push_back(id);
        return true;
    }

    void TearDown() override
    {
        for (const auto& id : added)
            UnRegCmdDefItem(id);
    }

private:
    std::vector<std::string> added;
};

TEST_F(CommandHierarchy, ResolvesChildrenAfterTheirParentIsRegistered)
{
    ASSERT_TRUE(Add("test_child", "test_parent"));
    EXPECT_TRUE(GetCmdDefItemGrp().empty());
    ASSERT_TRUE(Add("test_parent", "root"));

    const auto commands = GetCmdDefItemGrp();
    ASSERT_FALSE(commands.empty());
    EXPECT_EQ(commands.front()->id, "root");
    std::unordered_set<std::string> visited;
    for (const auto* item : commands)
    {
        const auto& parent = std::get<CmdCommandItem>(item->data).head.parent;
        if (parent)
            EXPECT_EQ(visited.count(*parent), 1u);
        EXPECT_TRUE(visited.insert(item->id).second);
    }
    EXPECT_EQ(visited.count("test_child"), 1u);

    UnRegCmdDefItem("test_parent");
    EXPECT_TRUE(GetCmdDefItemGrp().empty());
    ASSERT_TRUE(Add("test_parent", "root"));
    EXPECT_EQ(GetCmdDefItemGrp().size(), commands.size());
}

TEST_F(CommandHierarchy, RejectsAnExtraRoot)
{
    ASSERT_TRUE(Add("test_root", std::nullopt));
    EXPECT_TRUE(GetCmdDefItemGrp().empty());
}

TEST_F(CommandHierarchy, RejectsSelfReferenceAndDisconnectedCycle)
{
    EXPECT_FALSE(Add("test_self", "test_self"));
    ASSERT_TRUE(Add("test_a", "test_b"));
    ASSERT_TRUE(Add("test_b", "test_a"));
    EXPECT_TRUE(GetCmdDefItemGrp().empty());
}
} // namespace
