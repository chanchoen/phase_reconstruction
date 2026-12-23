#include "core/io/ply/ply_ascii_column_reader.h"

#include <gtest/gtest.h>

#include <clocale>
#include <sstream>
#include <string>
#include <vector>

namespace phase::core::io {

static PlyColumnRequest RequestOf(const char* element, const char* property) {
  PlyColumnRequest request;
  request.set_element(element);
  request.set_property(property);
  return request;
}

static std::optional<PlyValueColumns> ReadColumns(const std::string& text,
                                                  const std::vector<PlyColumnRequest>& requests) {
  std::istringstream stream(text);
  tinyply::PlyFile file;
  if (!file.parse_header(stream)) {
    return std::nullopt;
  }
  return PlyAsciiColumnReader::Run(&stream, file.get_elements(), requests);
}

static std::string TwoFacesText() {
  return "ply\n"
         "format ascii 1.0\n"
         "element vertex 3\n"
         "property float x\n"
         "property float confidence\n"
         "element face 2\n"
         "property list uchar int vertex_indices\n"
         "property uchar flags\n"
         "end_header\n"
         "0.5 9\n"
         "1.5 9\n"
         "-2 9\n"
         "3 0 1 2 7\n"
         "4 2 1 0 1 7\n";
}

TEST(PlyAsciiColumnReaderTest, ReadsRequestedPropertiesAndSkipsTheRest) {
  const std::optional<PlyValueColumns> columns =
      ReadColumns(TwoFacesText(), {RequestOf("vertex", "x"), RequestOf("face", "vertex_indices")});
  ASSERT_TRUE(columns.has_value());
  EXPECT_EQ(columns->size(), 2u);
  EXPECT_EQ(columns->at("vertex.x"), (std::vector<double>{0.5, 1.5, -2.0}));
  EXPECT_EQ(columns->at("face.vertex_indices"), (std::vector<double>{3, 0, 1, 2, 4, 2, 1, 0, 1}));
}

TEST(PlyAsciiColumnReaderTest, RejectsTruncatedAndNonNumericData) {
  EXPECT_FALSE(ReadColumns("ply\nformat ascii 1.0\nelement vertex 2\nproperty float x\n"
                           "end_header\n1\n",
                           {RequestOf("vertex", "x")})
                   .has_value());
  EXPECT_FALSE(ReadColumns("ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\n"
                           "end_header\nabc\n",
                           {RequestOf("vertex", "x")})
                   .has_value());
}

TEST(PlyAsciiColumnReaderTest, ReadsSignsAndExponentsAndRejectsTrailingCharacters) {
  const std::string header =
      "ply\nformat ascii 1.0\nelement vertex 2\nproperty float x\nend_header\n";
  const std::optional<PlyValueColumns> columns =
      ReadColumns(header + "+1.25\n-2.5e-1\n", {RequestOf("vertex", "x")});
  ASSERT_TRUE(columns.has_value());
  EXPECT_EQ(columns->at("vertex.x"), (std::vector<double>{1.25, -0.25}));
  EXPECT_FALSE(ReadColumns(header + "1.25x\n1\n", {RequestOf("vertex", "x")}).has_value());
}

TEST(PlyAsciiColumnReaderTest, IgnoresTheDecimalCommaOfTheProcessLocale) {
  const std::string previous = std::setlocale(LC_NUMERIC, nullptr);
  if (std::setlocale(LC_NUMERIC, "de_DE.UTF-8") == nullptr &&
      std::setlocale(LC_NUMERIC, "de-DE") == nullptr) {
    GTEST_SKIP() << "no locale with a decimal comma is installed";
  }
  const std::optional<PlyValueColumns> columns =
      ReadColumns(TwoFacesText(), {RequestOf("vertex", "x")});
  std::setlocale(LC_NUMERIC, previous.c_str());
  ASSERT_TRUE(columns.has_value());
  EXPECT_EQ(columns->at("vertex.x"), (std::vector<double>{0.5, 1.5, -2.0}));
}

TEST(PlyAsciiColumnReaderTest, AColumnRequestKeyJoinsElementAndProperty) {
  EXPECT_EQ(RequestOf("face", "vertex_indices").Key(), "face.vertex_indices");
}

}  // namespace phase::core::io
