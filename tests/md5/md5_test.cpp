#include <filesystem>
#include <fstream>
#include <ostream>
#include <string>
#include <string_view>
#include <gtest/gtest.h>
#include "md5/md5.h"
#include "uuid/uuid.h"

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

void PrintTo(const Md5Case& param, std::ostream* out)
{
    switch (param.type)
    {
    case Md5Type::Lower32: *out << "Lower32"; break;
    case Md5Type::Upper32: *out << "Upper32"; break;
    case Md5Type::Lower16: *out << "Lower16"; break;
    case Md5Type::Upper16: *out << "Upper16"; break;
    }
}

constexpr Md5Case abcFormats[] = {
    {Md5Type::Lower32, "900150983cd24fb0d6963f7d28e17f72"},
    {Md5Type::Upper32, "900150983CD24FB0D6963F7D28E17F72"},
    {Md5Type::Lower16, "3cd24fb0d6963f7d"},
    {Md5Type::Upper16, "3CD24FB0D6963F7D"}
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
                         ::testing::ValuesIn(abcFormats));

class EncodeFileMd5Test : public ::testing::Test
{
protected:
    std::filesystem::path path;

    void SetUp() override
    {
        const auto dir = std::filesystem::temp_directory_path() / ("devcaddy-md5-" + GenerateUuidV4());
        ASSERT_TRUE(std::filesystem::create_directory(dir)) << dir;
        path = dir / "input.bin";
    }

    void TearDown() override
    {
        if (path.empty())
            return;

        std::filesystem::remove(path);
        std::filesystem::remove(path.parent_path());
    }

    bool WriteFile(std::string_view data)
    {
        std::ofstream file(path, std::ios::binary);
        file.write(data.data(), static_cast<std::streamsize>(data.size()));
        file.close();
        return file.good();
    }
};

TEST_F(EncodeFileMd5Test, RejectsMissingFile)
{
    EXPECT_FALSE(EncodeFileMd5(path).has_value());
}

TEST_F(EncodeFileMd5Test, AcceptsEmptyFile)
{
    ASSERT_TRUE(WriteFile(""));
    const auto result = EncodeFileMd5(path);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "d41d8cd98f00b204e9800998ecf8427e");
}

TEST_F(EncodeFileMd5Test, HashesBinaryBytesWithoutTextConversion)
{
    const std::string_view input{"a\0b\r\n\x1a\xff", 7};
    ASSERT_TRUE(WriteFile(input));
    const auto result = EncodeFileMd5(path);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "6b945d77d4b2f82bfbd8b2cb16aee184");
}

TEST_F(EncodeFileMd5Test, MatchesInMemoryDigestAcrossBufferBoundaries)
{
    constexpr std::size_t block = 64 * 1024;
    for (const auto size : {block - 1, block, block + 1, 2 * block + 17})
    {
        SCOPED_TRACE(size);
        std::string input(size, 'a');
        input.back() = 'b';
        ASSERT_TRUE(WriteFile(input));

        const auto expected = EncodeMd5(input);
        ASSERT_TRUE(expected.has_value());
        EXPECT_EQ(EncodeFileMd5(path), expected);
    }
}

class EncodeFileMd5FormatTest : public EncodeFileMd5Test,
                                public ::testing::WithParamInterface<Md5Case>
{};

TEST_P(EncodeFileMd5FormatTest, FormatsDigest)
{
    const auto& param = GetParam();
    ASSERT_TRUE(WriteFile("abc"));
    const auto result = EncodeFileMd5(path, param.type);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, param.expected);
}

INSTANTIATE_TEST_SUITE_P(AllFormats, EncodeFileMd5FormatTest,
                         ::testing::ValuesIn(abcFormats));
