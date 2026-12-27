#include <gtest/gtest.h>
#include "json/json.h"

TEST(FormatJsonTest, IndentsNestedValuesByFourSpaces)
{
    const auto result = FormatJson(R"({"items":[{"id":1}]})", JsonType::Indent);
    const char* expected = R"({
    "items": [
        {
            "id": 1
        }
    ]
})";

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, expected);
}

TEST(FormatJsonTest, CompactsWithoutChangingStringContent)
{
    const char* input = R"({
        "text" : "a  b\n\"c\""
    })";
    const char* expected = R"({"text":"a  b\n\"c\""})";

    const auto result = FormatJson(input, JsonType::Oneline);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, expected);
}

TEST(FormatJsonTest, RejectsUnsupportedMode)
{
    EXPECT_FALSE(FormatJson("{}", static_cast<JsonType>(99)).has_value());
}

class FormatJsonModeTest : public ::testing::TestWithParam<JsonType>
{};

TEST_P(FormatJsonModeTest, AcceptsEmptyContainersAndScalarRoots)
{
    for(const char* input : {"{}", "[]", "null", "true", "42", R"("")"})
    {
        SCOPED_TRACE(::testing::PrintToString(input));
        const auto result = FormatJson(input, GetParam());
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(*result, input);
    }
}

TEST_P(FormatJsonModeTest, RejectsInvalidInput)
{
    for(const char* input : {"", " \t\t\n", R"({"a":1,})", R"({"a":)", "{} []"})
    {
        SCOPED_TRACE(::testing::PrintToString(input));
        EXPECT_FALSE(FormatJson(input, GetParam()).has_value());
    }
}

INSTANTIATE_TEST_SUITE_P(BothModes, 
    FormatJsonModeTest,
    ::testing::Values(JsonType::Indent, JsonType::Oneline));
