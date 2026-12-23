#include "core/io/ply/ply_header_reader.h"

#include <gtest/gtest.h>

#include <fstream>
#include <string>

#include "point_cloud_test_support.h"

namespace phase::core::io {

using test_support::ScopedPointCloudTempDirectory;

TEST(PlyHeaderReader, ParsesFormatElementsAndProperties) {
  const ScopedPointCloudTempDirectory directory;
  const std::string header =
      "ply\r\nformat binary_big_endian 1.0\r\ncomment made by hand\r\nobj_info scanner\r\n"
      "element vertex 7\r\nproperty double x\r\nproperty float32 y\r\nproperty float z\r\n"
      "property uint8 red\r\nelement face 2\r\nproperty list uchar int vertex_indices\r\n"
      "end_header\r\n";
  const std::filesystem::path path = directory.WriteText("a.ply", header + "data");
  const std::optional<PlyHeader> parsed = PlyHeaderReader::Run(path);
  ASSERT_TRUE(parsed.has_value());
  EXPECT_EQ(parsed->format(), PlyFormat::kBinaryBigEndian);
  EXPECT_EQ(parsed->data_offset(), header.size());
  ASSERT_EQ(parsed->comments().size(), 1u);
  EXPECT_EQ(parsed->comments()[0].substr(0, 12), "made by hand");
  ASSERT_EQ(parsed->elements().size(), 2u);
  const PlyElement* vertex = parsed->FindElement("vertex");
  ASSERT_NE(vertex, nullptr);
  EXPECT_EQ(vertex->count(), 7u);
  ASSERT_EQ(vertex->properties().size(), 4u);
  EXPECT_EQ(vertex->FindProperty("x")->type(), PlyScalarType::kFloat64);
  EXPECT_EQ(vertex->FindProperty("y")->type(), PlyScalarType::kFloat32);
  EXPECT_EQ(vertex->FindProperty("red")->type(), PlyScalarType::kUint8);
  const PlyProperty* indices = parsed->FindElement("face")->FindProperty("vertex_indices");
  ASSERT_NE(indices, nullptr);
  EXPECT_TRUE(indices->is_list());
  EXPECT_EQ(indices->count_type(), PlyScalarType::kUint8);
  EXPECT_EQ(indices->type(), PlyScalarType::kInt32);
}

TEST(PlyHeaderReader, ReadsEachFormat) {
  const ScopedPointCloudTempDirectory directory;
  for (const auto& [name, format] :
       {std::pair<const char*, PlyFormat>{"ascii", PlyFormat::kAscii},
        std::pair<const char*, PlyFormat>{"binary_little_endian", PlyFormat::kBinaryLittleEndian},
        std::pair<const char*, PlyFormat>{"binary_big_endian", PlyFormat::kBinaryBigEndian}}) {
    const std::filesystem::path path =
        directory.WriteText(std::string(name) + ".ply", "ply\nformat " + std::string(name) +
                                                            " 1.0\nelement vertex 0\nend_header\n");
    const std::optional<PlyHeader> parsed = PlyHeaderReader::Run(path);
    ASSERT_TRUE(parsed.has_value()) << name;
    EXPECT_EQ(parsed->format(), format) << name;
  }
}

TEST(PlyHeaderReader, RejectsMalformedHeaders) {
  const ScopedPointCloudTempDirectory directory;
  EXPECT_FALSE(PlyHeaderReader::Run(directory.path() / "missing.ply").has_value());
  for (const auto* text : {
           "plyx\nformat ascii 1.0\nend_header\n",
           "ply\nformat ascii 2.0\nend_header\n",
           "ply\nformat utf8 1.0\nend_header\n",
           "ply\nelement vertex 1\nproperty float x\nend_header\n",
           "ply\nformat ascii 1.0\nproperty float x\nend_header\n",
           "ply\nformat ascii 1.0\nelement vertex -1\nend_header\n",
           "ply\nformat ascii 1.0\nelement vertex\nend_header\n",
           "ply\nformat ascii 1.0\nelement vertex +1\nproperty float x\nend_header\n",
           "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x y\nend_header\n",
           "ply\nformat ascii 1.0\nelement vertex 1\nproperty list uchar x\nend_header\n",
           "PLY\nformat ascii 1.0\nelement vertex 0\nend_header\n",
           "ply\nformat ascii 1.0\nelement vertex 1\nproperty half x\nend_header\n",
           "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\nproperty float x\n"
           "end_header\n",
           "ply\nformat ascii 1.0\nelement vertex 1\nelement vertex 1\nend_header\n",
           "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\n",
           "ply\nformat ascii 1.0\nformat ascii 1.0\nend_header\n",
           "ply\nformat ascii 1.0\nunknown keyword\nend_header\n",
           "ply\nformat ascii 1.0\nelement junk 5\nelement vertex 1\nproperty float x\n"
           "end_header\n",
           "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\nelement junk 5\n"
           "end_header\n",
       }) {
    const std::filesystem::path path = directory.WriteText("bad.ply", text);
    EXPECT_FALSE(PlyHeaderReader::Run(path).has_value()) << text;
  }
}

TEST(PlyHeaderReader, BoundsTheHeaderAndAcceptsEmptyElements) {
  const ScopedPointCloudTempDirectory directory;
  const std::string comment = "comment " + std::string(1 << 20, 'x') + "\n";
  EXPECT_FALSE(
      PlyHeaderReader::Run(directory.WriteText("long.ply", "ply\nformat ascii 1.0\n" + comment +
                                                               "element vertex 0\nend_header\n"))
          .has_value());
  const std::optional<PlyHeader> parsed = PlyHeaderReader::Run(directory.WriteText(
      "empty.ply",
      "ply\nformat ascii 1.0\nelement none 0\nelement vertex 0\nproperty float x\n"
      "end_header\n"));
  ASSERT_TRUE(parsed.has_value());
  EXPECT_EQ(parsed->elements().size(), 2u);
}

TEST(PlyHeaderReaderTest, ScalarSizeIsTheByteWidthOfEachType) {
  EXPECT_EQ(PlyHeaderReader::ScalarSize(PlyScalarType::kInt8), 1u);
  EXPECT_EQ(PlyHeaderReader::ScalarSize(PlyScalarType::kUint8), 1u);
  EXPECT_EQ(PlyHeaderReader::ScalarSize(PlyScalarType::kInt16), 2u);
  EXPECT_EQ(PlyHeaderReader::ScalarSize(PlyScalarType::kUint16), 2u);
  EXPECT_EQ(PlyHeaderReader::ScalarSize(PlyScalarType::kInt32), 4u);
  EXPECT_EQ(PlyHeaderReader::ScalarSize(PlyScalarType::kUint32), 4u);
  EXPECT_EQ(PlyHeaderReader::ScalarSize(PlyScalarType::kFloat32), 4u);
  EXPECT_EQ(PlyHeaderReader::ScalarSize(PlyScalarType::kFloat64), 8u);
}

}  // namespace phase::core::io
