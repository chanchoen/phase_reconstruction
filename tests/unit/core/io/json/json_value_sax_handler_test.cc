#include "core/io/json/json_value_sax_handler.h"

#include <gtest/gtest.h>

#include <string>
#include <string_view>

namespace phase::core::io {

static bool Parse(std::string_view text, JsonValueSaxHandler* handler) {
  const char* const begin = text.data();
  const char* const end = text.data() + text.size();
  return nlohmann::json::sax_parse(begin, end, handler);
}

TEST(JsonValueSaxHandlerTest, BuildsNestedValuesInDocumentOrder) {
  JsonValueSaxHandler handler(JsonValueSaxHandler::RepeatedKeys::kReject);
  ASSERT_TRUE(Parse(R"({"z":[1,{"k":"v"}],"a":null,"m":false})", &handler)) << handler.failure();
  const JsonValue root = handler.TakeRoot();
  ASSERT_EQ(root.kind(), JsonValue::Kind::kObject);
  ASSERT_EQ(root.members().size(), 3u);
  EXPECT_EQ(root.members()[0].first, "z");
  EXPECT_EQ(root.members()[1].first, "a");
  EXPECT_EQ(root.members()[2].first, "m");
  const JsonValue& z = root.members()[0].second;
  ASSERT_EQ(z.elements().size(), 2u);
  EXPECT_DOUBLE_EQ(z.elements()[0].number(), 1.0);
  EXPECT_EQ(z.elements()[1].Find("k")->text(), "v");
  EXPECT_EQ(root.Find("a")->kind(), JsonValue::Kind::kNull);
  EXPECT_EQ(root.Find("m")->kind(), JsonValue::Kind::kBoolean);
}

TEST(JsonValueSaxHandlerTest, RepeatedNamesFailOnlyWhenRejected) {
  JsonValueSaxHandler lenient(JsonValueSaxHandler::RepeatedKeys::kAccept);
  EXPECT_TRUE(Parse(R"({"a":1,"a":2})", &lenient));
  JsonValueSaxHandler strict(JsonValueSaxHandler::RepeatedKeys::kReject);
  EXPECT_FALSE(Parse(R"({"a":1,"a":2})", &strict));
  EXPECT_EQ(strict.failure(), "member 'a' appears more than once");
}

TEST(JsonValueSaxHandlerTest, StopsAtTheDepthLimit) {
  JsonValueSaxHandler shallow(JsonValueSaxHandler::RepeatedKeys::kReject);
  EXPECT_TRUE(Parse(std::string(64, '[') + std::string(64, ']'), &shallow));
  JsonValueSaxHandler deep(JsonValueSaxHandler::RepeatedKeys::kReject);
  EXPECT_FALSE(Parse(std::string(65, '[') + std::string(65, ']'), &deep));
  EXPECT_EQ(deep.failure(), "arrays and objects nest more than 64 deep");
}

TEST(JsonValueSaxHandlerTest, SyntaxErrorsKeepTheReasonAndAddTheByte) {
  JsonValueSaxHandler handler(JsonValueSaxHandler::RepeatedKeys::kReject);
  EXPECT_FALSE(Parse("[tru]", &handler));
  EXPECT_EQ(handler.failure().find("[json.exception"), std::string::npos) << handler.failure();
  EXPECT_EQ(handler.failure().find("parse error at line"), std::string::npos) << handler.failure();
  EXPECT_NE(handler.failure().find("invalid literal"), std::string::npos) << handler.failure();
  EXPECT_NE(handler.failure().find("(at byte "), std::string::npos) << handler.failure();

  JsonValueSaxHandler overflow(JsonValueSaxHandler::RepeatedKeys::kReject);
  EXPECT_FALSE(Parse("1e999", &overflow));
  EXPECT_NE(overflow.failure().find("number overflow"), std::string::npos) << overflow.failure();
}

}  // namespace phase::core::io
