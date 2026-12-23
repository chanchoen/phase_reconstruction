#include "core/io/json/json_text_converter.h"

#include <gtest/gtest.h>

#include <limits>
#include <string>

namespace phase::core::io {

static std::string NumberText(double value) {
  return JsonTextConverter::Run(JsonTextConverter::Number(value));
}

static std::string FloatText(float value) {
  return JsonTextConverter::Run(JsonTextConverter::FloatNumber(value));
}

TEST(JsonTextConverterTest, SortsKeysAndDropsWhitespace) {
  nlohmann::json value = nlohmann::json::object();
  value["b"] = nlohmann::json::array({1, true, nullptr});
  value["a"] = nlohmann::json::object();
  value["a"]["z"] = "x";
  value["a"]["y"] = JsonTextConverter::Number(-0.5);
  value["B"] = "upper case sorts first";
  EXPECT_EQ(JsonTextConverter::Run(value),
            R"({"B":"upper case sorts first","a":{"y":-0.5,"z":"x"},"b":[1,true,null]})");
}

TEST(JsonTextConverterTest, PrintsIntegersWithoutAFractionAndOtherNumbersShortest) {
  EXPECT_EQ(NumberText(0.0), "0");
  EXPECT_EQ(NumberText(-0.0), "0");
  EXPECT_EQ(NumberText(30000.0), "30000");
  EXPECT_EQ(NumberText(4294967295.0), "4294967295");
  EXPECT_EQ(NumberText(-9007199254740991.0), "-9007199254740991");
  EXPECT_EQ(NumberText(0.1), "0.1");
  EXPECT_EQ(NumberText(1.6e-4), "0.00016");
  EXPECT_EQ(NumberText(1e-5), "1e-05");
  EXPECT_EQ(NumberText(1.5e300), "1.5e+300");
  EXPECT_EQ(NumberText(1.0 / 3.0), "0.3333333333333333");
  EXPECT_EQ(NumberText(static_cast<double>(0.1f)), "0.10000000149011612");
  EXPECT_EQ(NumberText(std::numeric_limits<double>::infinity()), "null");
  EXPECT_EQ(NumberText(std::numeric_limits<double>::quiet_NaN()), "null");
}

TEST(JsonTextConverterTest, PrintsFloatsInTheirShortestFloatForm) {
  EXPECT_EQ(FloatText(0.1f), "0.1");
  EXPECT_EQ(FloatText(0.8f), "0.8");
  EXPECT_EQ(FloatText(2.0f), "2");
  EXPECT_EQ(FloatText(-1.5f), "-1.5");
  EXPECT_EQ(FloatText(std::numeric_limits<float>::infinity()), "null");
}

TEST(JsonTextConverterTest, EscapesOnlyWhatJsonRequiresAndKeepsUtf8) {
  const nlohmann::json value = "a\"b\\c/\n\t\x01\x7f \xC3\xA9";
  EXPECT_EQ(JsonTextConverter::Run(value), "\"a\\\"b\\\\c/\\n\\t\\u0001\x7f \xC3\xA9\"");
}

TEST(JsonTextConverterTest, ReplacesBytesThatAreNotUtf8InsteadOfThrowing) {
  const nlohmann::json value = std::string(
      "a\xFF"
      "b");
  EXPECT_EQ(JsonTextConverter::Run(value),
            "\"a\xEF\xBF\xBD"
            "b\"");
}

TEST(JsonTextConverterTest, IndentsInInsertionOrderWithAFinalNewline) {
  nlohmann::ordered_json value = nlohmann::ordered_json::object();
  value["z"] = 1;
  value["a"] = nlohmann::ordered_json::array();
  EXPECT_EQ(JsonTextConverter::RunIndented(value), "{\n  \"z\": 1,\n  \"a\": []\n}\n");
}

}  // namespace phase::core::io
