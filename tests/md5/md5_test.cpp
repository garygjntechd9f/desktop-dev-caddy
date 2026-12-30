#include <string_view>
#include <gtest/gtest.h>
#include "md5/md5.h"

TEST(EncodeMd5Test, DefaultsToLower32)
{
    const auto result  = EncodeMd5("abc");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "900150983cd24fb0d6963f7d28e17f72");
}

TEST(EncodeMd5Test, AcceptsEmptyInput)
{
    const auto result  = EncodeMd5("");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "d41d8cd98f00b204e9800998ecf8427e");
}

TEST(EncodeMd5Test, IncludesEmbeddedNullByte)
{
    const std::string_view input{"a\0b", 3};
    const auto result = EncodeMd5(input);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "70350f6027bce3713f6b76473084309b");
}

struct Md5Case
{
    Md5Type type;
    const char* expected;
};

class EncodeMd5FormatTest : public ::testing::TestWithParam<Md5Case>
{};

TEST_P(EncodeMd5FormatTest, FormatsDigest)
{
    const auto& param = GetParam();
    const auto result = EncodeMd5("abc", param.type);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, param.expected);
}

INSTANTIATE_TEST_SUITE_P(AllFormats, EncodeMd5FormatTest,
        ::testing::Values(
            Md5Case{Md5Type::Lower32, "900150983cd24fb0d6963f7d28e17f72"},
            Md5Case{Md5Type::Upper32, "900150983CD24FB0D6963F7D28E17F72"},
            Md5Case{Md5Type::Lower16, "3cd24fb0d6963f7d"},
            Md5Case{Md5Type::Upper16, "3CD24FB0D6963F7D"}));