#include "core/io/pose_model/pose_model_text_token_parser.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace phase::core::io {

TEST(PoseModelTextTokenParserTest, TrimAndTokenizeSplitOnAnyWhitespace) {
  EXPECT_EQ(PoseModelTextTokenParser::Trim("  \t1 2\r\n"), "1 2");
  EXPECT_EQ(PoseModelTextTokenParser::Trim(" \t "), "");
  const std::vector<std::string_view> tokens = PoseModelTextTokenParser::Tokenize("1\t 2.5  name");
  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0], "1");
  EXPECT_EQ(tokens[1], "2.5");
  EXPECT_EQ(tokens[2], "name");
}

TEST(PoseModelTextTokenParserTest, CommentsAndBlankLinesAreNotData) {
  EXPECT_FALSE(PoseModelTextTokenParser::IsDataLine(""));
  EXPECT_FALSE(PoseModelTextTokenParser::IsDataLine("# Camera list"));
  EXPECT_TRUE(PoseModelTextTokenParser::IsDataLine("1 PINHOLE"));
}

TEST(PoseModelTextTokenParserTest, UnsignedTokensMustBeWholeAndInRange) {
  EXPECT_EQ(PoseModelTextTokenParser::ParseUnsigned<std::uint32_t>("42"), 42u);
  EXPECT_FALSE(PoseModelTextTokenParser::ParseUnsigned<std::uint32_t>("42x").has_value());
  EXPECT_FALSE(PoseModelTextTokenParser::ParseUnsigned<std::uint32_t>("-1").has_value());
  EXPECT_FALSE(PoseModelTextTokenParser::ParseUnsigned<std::uint8_t>("256").has_value());
  EXPECT_TRUE(PoseModelTextTokenParser::AreUnsigned<std::uint32_t>({"x", "1", "2"}, 1));
  EXPECT_FALSE(PoseModelTextTokenParser::AreUnsigned<std::uint32_t>({"1", "x"}, 0));
}

TEST(PoseModelTextTokenParserTest, DoublesMustBeWholeAndFinite) {
  PoseModelTextTokenParser parser;
  EXPECT_EQ(parser.ParseDouble("1.5e2"), 150.0);
  EXPECT_FALSE(parser.ParseDouble("1.5x").has_value());
  EXPECT_FALSE(parser.ParseDouble("nan").has_value());
  EXPECT_FALSE(parser.ParseDouble("inf").has_value());
  const std::optional<std::vector<double>> values = parser.ParseDoubles({"a", "1", "2.5"}, 1, 3);
  ASSERT_TRUE(values.has_value());
  EXPECT_EQ(*values, (std::vector<double>{1.0, 2.5}));
  EXPECT_FALSE(parser.ParseDoubles({"1", "b"}, 0, 2).has_value());
}

}  // namespace phase::core::io
