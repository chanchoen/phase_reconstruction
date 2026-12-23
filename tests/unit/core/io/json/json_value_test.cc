#include "core/io/json/json_value.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "core/io/json/json_document_reader.h"

namespace phase::core::io {

TEST(JsonValueTest, FindReturnsTheFirstMemberWithTheKey) {
  JsonValue first;
  first.set_kind(JsonValue::Kind::kNumber);
  first.set_number(1.0);
  JsonValue second;
  second.set_kind(JsonValue::Kind::kNumber);
  second.set_number(2.0);
  JsonValue object;
  object.set_kind(JsonValue::Kind::kObject);
  object.members().emplace_back("a", first);
  object.members().emplace_back("a", second);

  const JsonValue* found = object.Find("a");
  ASSERT_NE(found, nullptr);
  EXPECT_DOUBLE_EQ(found->number(), 1.0);
  EXPECT_EQ(object.Find("b"), nullptr);
}

TEST(JsonValueTest, StartsNullAndKeepsTheFieldsItIsGiven) {
  JsonValue value;
  EXPECT_EQ(value.kind(), JsonValue::Kind::kNull);
  EXPECT_FALSE(value.boolean());
  EXPECT_EQ(value.number(), 0.0);
  EXPECT_TRUE(value.text().empty());
  EXPECT_TRUE(value.elements().empty());
  EXPECT_TRUE(value.members().empty());
  const std::vector<JsonValue> elements = {JsonValue::Number(3)};
  const std::vector<std::pair<std::string, JsonValue>> members = {{"k", JsonValue::Boolean(true)}};
  value.set_kind(JsonValue::Kind::kString);
  value.set_boolean(true);
  value.set_number(1.5);
  value.set_text("t");
  value.set_elements(elements);
  value.set_members(members);
  EXPECT_EQ(value.kind(), JsonValue::Kind::kString);
  EXPECT_TRUE(value.boolean());
  EXPECT_EQ(value.number(), 1.5);
  EXPECT_EQ(value.text(), "t");
  EXPECT_EQ(value.elements(), elements);
  EXPECT_EQ(value.members(), members);
}

TEST(JsonValueTest, FindOnANonObjectReturnsNothing) {
  JsonValue array;
  array.set_kind(JsonValue::Kind::kArray);
  array.members().emplace_back("a", JsonValue());
  EXPECT_EQ(array.Find("a"), nullptr);
}

TEST(JsonValueTest, FactoriesSetTheKindAndTheMatchingField) {
  EXPECT_TRUE(JsonValue::Null().is_null());
  EXPECT_TRUE(JsonValue().is_null());
  const JsonValue boolean = JsonValue::Boolean(true);
  EXPECT_TRUE(boolean.is_boolean());
  EXPECT_TRUE(boolean.boolean());
  const JsonValue number = JsonValue::Number(2.5);
  EXPECT_TRUE(number.is_number());
  EXPECT_EQ(number.number(), 2.5);
  const JsonValue count = JsonValue::Count(std::size_t{7});
  EXPECT_TRUE(count.is_number());
  EXPECT_EQ(count.number(), 7.0);
  const JsonValue text = JsonValue::String("hello");
  EXPECT_TRUE(text.is_string());
  EXPECT_EQ(text.text(), "hello");
  EXPECT_TRUE(JsonValue::Array().is_array());
  EXPECT_TRUE(JsonValue::Array().elements().empty());
  EXPECT_TRUE(JsonValue::Object().is_object());
  EXPECT_TRUE(JsonValue::Object().members().empty());
  const JsonValue strings = JsonValue::StringArray({"a", "b"});
  ASSERT_TRUE(strings.is_array());
  ASSERT_EQ(strings.elements().size(), 2u);
  EXPECT_EQ(strings.elements()[1], JsonValue::String("b"));
}

TEST(JsonValueTest, SetReplacesAnExistingMemberInPlaceAndFindReadsIt) {
  JsonValue object = JsonValue::Object();
  object.Set("a", JsonValue::Number(1));
  object.Set("b", JsonValue::Number(2));
  JsonValue& replaced = object.Set("a", JsonValue::String("one"));
  EXPECT_EQ(replaced.text(), "one");
  ASSERT_EQ(object.members().size(), 2u);
  EXPECT_EQ(object.members()[0].first, "a");
  EXPECT_EQ(object.Find("a")->text(), "one");
  EXPECT_EQ(object.Find("b")->number(), 2.0);
  EXPECT_EQ(object.Find("c"), nullptr);
  EXPECT_EQ(JsonValue::Array().Find("a"), nullptr) << "only objects have members";
}

TEST(JsonValueTest, RemoveDropsOnlyTheNamedMember) {
  JsonValue object = JsonValue::Object();
  object.Set("a", JsonValue::Number(1));
  object.Set("b", JsonValue::Number(2));
  object.Remove("missing");
  EXPECT_EQ(object.members().size(), 2u);
  object.Remove("a");
  ASSERT_EQ(object.members().size(), 1u);
  EXPECT_EQ(object.members()[0].first, "b");
}

TEST(JsonValueTest, AppendAndSetRefuseTheWrongContainer) {
  JsonValue array = JsonValue::Array();
  JsonValue& appended = array.Append(JsonValue::Number(4));
  EXPECT_EQ(appended.number(), 4.0);
  ASSERT_EQ(array.elements().size(), 1u);
  EXPECT_THROW(array.Set("k", JsonValue::Null()), std::logic_error);
  JsonValue object = JsonValue::Object();
  EXPECT_THROW(object.Append(JsonValue::Null()), std::logic_error);
  JsonValue number = JsonValue::Number(1);
  EXPECT_THROW(number.Append(JsonValue::Null()), std::logic_error);
}

TEST(JsonValueTest, EqualityIgnoresMemberOrder) {
  EXPECT_EQ(JsonDocumentReader::Run(R"({"a":1,"b":[2]})"),
            JsonDocumentReader::Run(R"({"b":[2],"a":1})"));
  EXPECT_FALSE(JsonDocumentReader::Run(R"({"a":1})") == JsonDocumentReader::Run(R"({"a":2})"));
}

TEST(JsonValueTest, EqualityComparesKindsValuesAndElementOrder) {
  EXPECT_EQ(JsonValue::Null(), JsonValue::Null());
  EXPECT_FALSE(JsonValue::Number(0) == JsonValue::Boolean(false));
  EXPECT_FALSE(JsonValue::String("1") == JsonValue::Number(1));
  EXPECT_FALSE(JsonValue::StringArray({"a", "b"}) == JsonValue::StringArray({"b", "a"}));
  EXPECT_EQ(JsonValue::StringArray({"a", "b"}), JsonValue::StringArray({"a", "b"}));
  EXPECT_FALSE(JsonDocumentReader::Run(R"({"a":1})") ==
               JsonDocumentReader::Run(R"({"a":1,"b":2})"));
  EXPECT_FALSE(JsonDocumentReader::Run(R"({"a":1})") == JsonDocumentReader::Run(R"({"b":1})"));
}

}  // namespace phase::core::io
