#include "core/io/ply/ply_vertex_reader.h"

#include <gtest/gtest.h>

#include <fstream>
#include <string>
#include <vector>

#include "point_cloud_test_support.h"

namespace phase::core::io {

using test_support::PlyTestFaces;
using test_support::PlyTestWriter;
using test_support::ScopedPointCloudTempDirectory;

static std::optional<std::vector<PlyColumn>> ReadColumns(const std::filesystem::path& path,
                                                         const std::vector<std::string>& names) {
  const std::optional<PlyHeader> header = PlyHeaderReader::Run(path);
  if (!header) {
    return std::nullopt;
  }
  return PlyVertexReader::Run(path, *header, names);
}

TEST(PlyVertexReaderTest, ReadsRequestedColumnsInTheirFileTypes) {
  const ScopedPointCloudTempDirectory directory;
  for (const auto* format : {"ascii", "binary_little_endian", "binary_big_endian"}) {
    const std::filesystem::path path = directory.path() / (std::string(format) + ".ply");
    PlyTestWriter::Run(path, format,
                       {{"double", "x"}, {"short", "skipped"}, {"float", "y"}, {"uint", "id"}},
                       {{1.5, -2, 0.25, 4000000000.0}, {-3.0, 7, 8.0, 9}}, PlyTestFaces::kBefore);
    const std::optional<std::vector<PlyColumn>> columns = ReadColumns(path, {"id", "x", "y"});
    ASSERT_TRUE(columns.has_value()) << format;
    ASSERT_EQ(columns->size(), 3u);
    EXPECT_EQ((*columns)[0].type(), PlyScalarType::kUint32);
    EXPECT_EQ((*columns)[1].type(), PlyScalarType::kFloat64);
    EXPECT_EQ((*columns)[2].type(), PlyScalarType::kFloat32);
    EXPECT_EQ(PlyVertexReader::Value((*columns)[0], 0), 4000000000.0) << format;
    EXPECT_EQ(PlyVertexReader::Value((*columns)[0], 1), 9.0) << format;
    EXPECT_EQ(PlyVertexReader::Value((*columns)[1], 0), 1.5) << format;
    EXPECT_EQ(PlyVertexReader::Value((*columns)[1], 1), -3.0) << format;
    EXPECT_EQ(PlyVertexReader::Value((*columns)[2], 1), 8.0) << format;
  }
}

TEST(PlyVertexReaderTest, StopsAtTheVertexElement) {
  const ScopedPointCloudTempDirectory directory;
  const std::filesystem::path path = directory.WriteText(
      "after.ply",
      "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\nelement face 5\n"
      "property list uchar int vertex_indices\nend_header\n2.5\n");
  const std::optional<std::vector<PlyColumn>> columns = ReadColumns(path, {"x"});
  ASSERT_TRUE(columns.has_value());
  EXPECT_EQ(PlyVertexReader::Value((*columns)[0], 0), 2.5);
}

TEST(PlyVertexReaderTest, RefusesWhatItCannotReadSafely) {
  const ScopedPointCloudTempDirectory directory;
  const std::string vertex = "element vertex 1\nproperty float x\nproperty list uchar int l\n";
  const std::filesystem::path plain = directory.WriteText(
      "plain.ply", "ply\nformat binary_little_endian 1.0\n" + vertex + "end_header\n" +
                       std::string(4, '\0') + std::string(1, '\0'));
  EXPECT_TRUE(ReadColumns(plain, {"x"}).has_value());
  EXPECT_FALSE(ReadColumns(plain, {"l"}).has_value());
  EXPECT_FALSE(ReadColumns(plain, {"missing"}).has_value());
  EXPECT_FALSE(ReadColumns(plain, {}).has_value());
  EXPECT_FALSE(ReadColumns(plain, {"x", "x"}).has_value());

  const std::filesystem::path float_count = directory.WriteText(
      "float_count.ply",
      "ply\nformat binary_little_endian 1.0\nelement face 1\nproperty list double int i\n" +
          vertex + "end_header\n" + std::string(64, '\0'));
  EXPECT_FALSE(ReadColumns(float_count, {"x"}).has_value());

  const std::filesystem::path huge = directory.WriteText(
      "huge.ply",
      "ply\nformat binary_little_endian 1.0\nelement vertex 4000000000\nproperty double x\n"
      "end_header\n" +
          std::string(16, '\0'));
  EXPECT_FALSE(ReadColumns(huge, {"x"}).has_value());

  const std::filesystem::path short_body = directory.WriteText(
      "short.ply",
      "ply\nformat binary_little_endian 1.0\nelement face 2\n"
      "property list uchar int i\nelement vertex 1\nproperty float x\nend_header\n" +
          std::string(1, '\x03') + std::string(6, '\0'));
  EXPECT_FALSE(ReadColumns(short_body, {"x"}).has_value());
}

}  // namespace phase::core::io
