#include <gtest/gtest.h>
#include "uuid/uuid.h"
#include <regex>
#include <unordered_set>

TEST(GenerateUuidV4Test, ReturnCanoicalV4String)
{
    const std::regex pattern(R"([0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12})");

    for(int i=0; i<32; ++i)
    {
        const std::string uuid = GenerateUuidV4();
        ASSERT_TRUE(std::regex_match(uuid, pattern)) << "Invalid UUID v4: " << uuid;
    }
}

TEST(GenerateUuidV4Test, ProduceDistinctValuesInSample)
{
    std::unordered_set<std::string> seen;

    for(int i=0; i<1000; ++i)
    {
        const auto uuid = GenerateUuidV4();
        ASSERT_TRUE(seen.insert(uuid).second) << "Duplicate UUID at iteration " << ": " << uuid;
    }
}
