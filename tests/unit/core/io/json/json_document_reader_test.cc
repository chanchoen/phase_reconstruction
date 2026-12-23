#include "core/io/json/json_document_reader.h"

#include <gtest/gtest.h>

#include <optional>
#include <string>

namespace phase::core::io {

TEST(JsonDocumentReaderTest, ParsesFfprobeStyleDocument) {
  const std::optional<JsonValue> document = JsonDocumentReader::Run(R"({
    "programs": [

    ],
    "streams": [
        {
            "codec_name": "mpeg4",
            "width": 64,
            "height": 48,
            "avg_frame_rate": "10/1",
            "duration": "3.000000",
            "disposition": {"default": 1, "attached_pic": 0}
        }
    ],
    "format": {
        "duration": "3.000000"
    }
})");
  ASSERT_TRUE(document.has_value());
  ASSERT_EQ(document->kind(), JsonValue::Kind::kObject);
  const JsonValue* streams = document->Find("streams");
  ASSERT_NE(streams, nullptr);
  ASSERT_EQ(streams->kind(), JsonValue::Kind::kArray);
  ASSERT_EQ(streams->elements().size(), 1u);
  const JsonValue& stream = streams->elements()[0];
  EXPECT_EQ(stream.Find("codec_name")->text(), "mpeg4");
  EXPECT_DOUBLE_EQ(stream.Find("width")->number(), 64.0);
  EXPECT_EQ(stream.Find("avg_frame_rate")->text(), "10/1");
  EXPECT_DOUBLE_EQ(stream.Find("disposition")->Find("default")->number(), 1.0);
  EXPECT_EQ(stream.Find("missing"), nullptr);
  EXPECT_EQ(document->Find("format")->Find("duration")->text(), "3.000000");
  EXPECT_TRUE(document->Find("programs")->elements().empty());
}

TEST(JsonDocumentReaderTest, ParsesScalarsAndNumbers) {
  const std::optional<JsonValue> document =
      JsonDocumentReader::Run(R"([true, false, null, -0.5, 1e3, 2.5E-1, 0, -12])");
  ASSERT_TRUE(document.has_value());
  ASSERT_EQ(document->elements().size(), 8u);
  EXPECT_TRUE(document->elements()[0].boolean());
  EXPECT_EQ(document->elements()[1].kind(), JsonValue::Kind::kBoolean);
  EXPECT_FALSE(document->elements()[1].boolean());
  EXPECT_EQ(document->elements()[2].kind(), JsonValue::Kind::kNull);
  EXPECT_DOUBLE_EQ(document->elements()[3].number(), -0.5);
  EXPECT_DOUBLE_EQ(document->elements()[4].number(), 1000.0);
  EXPECT_DOUBLE_EQ(document->elements()[5].number(), 0.25);
  EXPECT_DOUBLE_EQ(document->elements()[6].number(), 0.0);
  EXPECT_DOUBLE_EQ(document->elements()[7].number(), -12.0);
}

TEST(JsonDocumentReaderTest, DecodesStringEscapesToUtf8) {
  const std::optional<JsonValue> document =
      JsonDocumentReader::Run(R"("a\"b\\c\/d\n\t\u00e9\u20ac\ud83d\ude00 /path with space/x.mp4")");
  ASSERT_TRUE(document.has_value());
  EXPECT_EQ(document->text(),
            "a\"b\\c/d\n\t\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80 /path with space/x.mp4");
}

TEST(JsonDocumentReaderTest, RejectsMalformedDocuments) {
  for (const auto* text : {"",
                           "{",
                           "[1,]",
                           "{\"a\" 1}",
                           "{\"a\":1,}",
                           "01",
                           "1.",
                           "-",
                           ".5",
                           "1e",
                           "tru",
                           "nul",
                           "\"unterminated",
                           "\"bad \\x escape\"",
                           "\"\\ud800\"",
                           "\"\\udc00\"",
                           "{} []",
                           "\"raw\ncontrol\"",
                           "{1: 2}",
                           "1e999"}) {
    EXPECT_FALSE(JsonDocumentReader::Run(text).has_value()) << text;
  }
}

TEST(JsonDocumentReaderTest, CapsNestingDepth) {
  const std::string shallow = std::string(60, '[') + std::string(60, ']');
  EXPECT_TRUE(JsonDocumentReader::Run(shallow).has_value());
  const std::string deep = std::string(100, '[') + std::string(100, ']');
  EXPECT_FALSE(JsonDocumentReader::Run(deep).has_value());
}

TEST(JsonDocumentReaderTest, KeepsMemberOrderAndTheFirstOfRepeatedNames) {
  const std::optional<JsonValue> document = JsonDocumentReader::Run(R"({"b":1,"a":2,"b":3})");
  ASSERT_TRUE(document.has_value());
  ASSERT_EQ(document->members().size(), 3u);
  EXPECT_EQ(document->members()[0].first, "b");
  EXPECT_EQ(document->members()[1].first, "a");
  EXPECT_DOUBLE_EQ(document->Find("b")->number(), 1.0);
}

TEST(JsonDocumentReaderTest, StrictReadingRejectsRepeatedNamesAndSaysWhy) {
  std::string failure;
  EXPECT_FALSE(JsonDocumentReader::RunStrict(R"({"a":{"x":1,"x":2}})", &failure).has_value());
  EXPECT_NE(failure.find("member 'x' appears more than once"), std::string::npos) << failure;

  const std::optional<JsonValue> nested =
      JsonDocumentReader::RunStrict(R"({"a":{"x":1},"b":{"x":2}})", &failure);
  ASSERT_TRUE(nested.has_value());
  EXPECT_DOUBLE_EQ(nested->Find("b")->Find("x")->number(), 2.0);
}

TEST(JsonDocumentReaderTest, StrictFailuresNameTheByteOffset) {
  std::string failure;
  EXPECT_FALSE(JsonDocumentReader::RunStrict("{\"a\": 1 x}", &failure).has_value());
  EXPECT_NE(failure.find("(at byte 8)"), std::string::npos) << failure;
  EXPECT_EQ(failure.find("[json.exception"), std::string::npos) << failure;

  EXPECT_FALSE(JsonDocumentReader::RunStrict("[1,", &failure).has_value());
  EXPECT_NE(failure.find("(at byte 3)"), std::string::npos) << failure;
}

TEST(JsonDocumentReaderTest, ReadsLargeIntegersAsTheNearestDouble) {
  const std::optional<JsonValue> document =
      JsonDocumentReader::Run("[9007199254740993, 18446744073709551615, -9223372036854775808]");
  ASSERT_TRUE(document.has_value());
  EXPECT_EQ(document->elements()[0].number(), 9007199254740992.0);
  EXPECT_EQ(document->elements()[1].number(), 18446744073709551616.0);
  EXPECT_EQ(document->elements()[2].number(), -9223372036854775808.0);
}

}  // namespace phase::core::io
