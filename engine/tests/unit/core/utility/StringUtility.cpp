#include <gtest/gtest.h>
#include "core/container/String.hpp"
#include "core/utility/Hash.hpp"

using namespace slug::core;

namespace
{

TEST(StringUtilityTest, SplitReturnsAllTokens)
{
    auto tokens = StringUtility::Split("alpha,beta,gamma", ",");

    ASSERT_EQ(tokens.size(), 3u);
    EXPECT_EQ(tokens[0], "alpha");
    EXPECT_EQ(tokens[1], "beta");
    EXPECT_EQ(tokens[2], "gamma");
}

TEST(StringUtilityTest, SplitPreservesEmptyTokens)
{
    auto tokens = StringUtility::Split("alpha,,gamma,", ",");

    ASSERT_EQ(tokens.size(), 4u);
    EXPECT_EQ(tokens[0], "alpha");
    EXPECT_EQ(tokens[1], "");
    EXPECT_EQ(tokens[2], "gamma");
    EXPECT_EQ(tokens[3], "");
}

TEST(StringUtilityTest, SnprintfAppendsFormattedText)
{
    String text = "value=";

    text += StringUtility::Snprintf("%d:%s", 42, "ok");

    EXPECT_EQ(text, "value=42:ok");
}

TEST(StringUtilityTest, ToStringConvertsPrimitiveValues)
{
    EXPECT_EQ(StringUtility::ToString(static_cast<int32_t>(-12)), "-12");
    EXPECT_EQ(StringUtility::ToString(static_cast<uint32_t>(12)), "12");
    EXPECT_EQ(StringUtility::ToString(1.5f), "1.500000");
}

TEST(StringUtilityTest, GetWstringConvertsAscii)
{
    WString ws = StringUtility::GetWstring("abc");

    ASSERT_EQ(ws.size(), 3u);
    EXPECT_EQ(ws[0], L'a');
    EXPECT_EQ(ws[1], L'b');
    EXPECT_EQ(ws[2], L'c');
}

TEST(StringUtilityTest, GetWstringConvertsJapanese)
{
    // UTF-8: "あいう" = U+3042 U+3044 U+3046
    WString ws = StringUtility::GetWstring("\xe3\x81\x82\xe3\x81\x84\xe3\x81\x86");

    ASSERT_EQ(ws.size(), 3u);
    EXPECT_EQ(ws[0], L'\u3042');
    EXPECT_EQ(ws[1], L'\u3044');
    EXPECT_EQ(ws[2], L'\u3046');
}

TEST(StringUtilityTest, GetStringConvertsJapanese)
{
    // U+3042 U+3044 U+3046 -> UTF-8: "あいう"
    WString ws;
    ws += L'\u3042';
    ws += L'\u3044';
    ws += L'\u3046';
    String s = StringUtility::GetString(ws);

    EXPECT_EQ(s, "\xe3\x81\x82\xe3\x81\x84\xe3\x81\x86");
}

TEST(StringUtilityTest, GetWstringAndGetStringRoundTripJapanese)
{
    // UTF-8 "日本語テスト"
    const String original = "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e\xe3\x83\x86\xe3\x82\xb9\xe3\x83\x88";

    String roundTrip = StringUtility::GetString(StringUtility::GetWstring(original));

    EXPECT_EQ(roundTrip, original);
}

TEST(StringUtilityTest, GetWstringAndGetStringRoundTripEmoji)
{
    // UTF-8 U+1F600 (grinning face)
    const String original = "\xf0\x9f\x98\x80";

    String roundTrip = StringUtility::GetString(StringUtility::GetWstring(original));

    EXPECT_EQ(roundTrip, original);
}

TEST(StringUtilityTest, GetWstringEmptyStringReturnsEmpty)
{
    EXPECT_TRUE(StringUtility::GetWstring("").empty());
}

TEST(StringUtilityTest, GetStringEmptyStringReturnsEmpty)
{
    EXPECT_TRUE(StringUtility::GetString(WString {}).empty());
}

TEST(StringUtilityTest, GetWstringAsciiSizeMatchesInput)
{
    WString ws = StringUtility::GetWstring("abc");

    EXPECT_EQ(ws.size(), 3u);
}

TEST(HashUtilityTest, CreateHash64UsesFnv1A)
{
    EXPECT_EQ(HashUtility::CreateHash64(""), 14695981039346656037ull);
    EXPECT_EQ(HashUtility::CreateHash64("slug"), 7696373693962291038ull);
}

TEST(HashUtilityTest, HashCombineChangesSeedAndIsDeterministic)
{
    size_t first = 0;
    size_t second = 0;

    HashUtility::HashCombine(first, 123u);
    HashUtility::HashCombine(second, 123u);

    EXPECT_NE(first, 0u);
    EXPECT_EQ(first, second);
}

}
