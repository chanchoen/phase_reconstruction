#include "core/io/ply/ply_ascii_number_facet.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <locale>
#include <sstream>
#include <string>

namespace phase::core::io {

static std::istringstream ParserOf(const std::string& text) {
  std::istringstream parser(text);
  parser.imbue(std::locale(std::locale::classic(), new PlyAsciiNumberFacet()));
  return parser;
}

TEST(PlyAsciiNumberFacetTest, ReadsFiniteAndNonFiniteReals) {
  std::istringstream parser = ParserOf("1.5e2 -0.25 nan -NaN +inf -Infinity 3\n");
  double value = 0.0;
  parser >> value;
  EXPECT_EQ(value, 150.0);
  parser >> value;
  EXPECT_EQ(value, -0.25);
  parser >> value;
  EXPECT_TRUE(std::isnan(value));
  parser >> value;
  EXPECT_TRUE(std::isnan(value));
  float single = 0.0f;
  parser >> single;
  EXPECT_EQ(single, std::numeric_limits<float>::infinity());
  parser >> value;
  EXPECT_EQ(value, -std::numeric_limits<double>::infinity());
  parser >> single;
  EXPECT_EQ(single, 3.0f);
  EXPECT_FALSE(parser.fail());
}

TEST(PlyAsciiNumberFacetTest, ReadsIntegersOnlyFromWholeIntegerTokens) {
  std::istringstream parser = ParserOf("+7 -300 3000000000 65535");
  int signed_value = 0;
  parser >> signed_value;
  EXPECT_EQ(signed_value, 7);
  short narrow = 0;
  parser >> narrow;
  EXPECT_EQ(narrow, -300);
  std::uint32_t wide = 0;
  parser >> wide;
  EXPECT_EQ(wide, 3000000000u);
  std::uint16_t half = 0;
  parser >> half;
  EXPECT_EQ(half, 65535u);
  EXPECT_FALSE(parser.fail());

  for (const auto* token : {"4.5", "-1", "nan", "inf", "7x", "1e3"}) {
    std::istringstream bad = ParserOf(token);
    std::uint32_t value = 0;
    bad >> value;
    EXPECT_TRUE(bad.fail()) << token;
  }
  std::istringstream overflow = ParserOf("3000000000");
  int value = 0;
  overflow >> value;
  EXPECT_TRUE(overflow.fail());
}

TEST(PlyAsciiNumberFacetTest, RejectsMalformedReals) {
  for (const auto* token : {"abc", "1.0.0", "--1", "0,5"}) {
    std::istringstream parser = ParserOf(token);
    double value = 0.0;
    parser >> value;
    EXPECT_TRUE(parser.fail()) << token;
  }
  std::istringstream empty = ParserOf("   ");
  double value = 0.0;
  empty >> value;
  EXPECT_TRUE(empty.fail());
}

}  // namespace phase::core::io
