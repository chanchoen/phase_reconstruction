#include "core/io/ply/point_cloud_ply_reader.h"

#include <gtest/gtest-spi.h>
#include <gtest/gtest.h>

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "core/io/ply/point_cloud_test_support.h"

namespace phase::core::io {

using test_support::PlyTestFaces;
using test_support::PlyTestProperty;
using test_support::PlyTestWriter;
using test_support::ScopedPointCloudTempDirectory;

static std::vector<PlyTestProperty> XyzRgbProperties() {
  return {{"float", "x"},   {"float", "y"},     {"float", "z"},
          {"uchar", "red"}, {"uchar", "green"}, {"uchar", "blue"}};
}

static std::vector<std::vector<double>> XyzRgbRows() {
  return {
      {0.5, -1.25, 2.0, 255, 0, 17}, {-3.0, 4.5, 0.125, 1, 2, 3}, {10.0, 20.0, -30.0, 128, 64, 32}};
}

static void ExpectXyzRgbRows(const domain::geometry::PointCloud& cloud) {
  const std::vector<std::vector<double>> rows = XyzRgbRows();
  ASSERT_EQ(cloud.size(), 3);
  ASSERT_TRUE(cloud.has_colors());
  EXPECT_FALSE(cloud.has_normals());
  for (Eigen::Index row = 0; row < 3; ++row) {
    for (int axis = 0; axis < 3; ++axis) {
      EXPECT_EQ(cloud.positions()(row, axis),
                static_cast<float>(rows[static_cast<std::size_t>(row)][axis]));
      EXPECT_EQ(cloud.colors()(row, axis),
                static_cast<std::uint8_t>(rows[static_cast<std::size_t>(row)][3 + axis]));
    }
  }
}

TEST(PointCloudPlyReader, ReadsAsciiAndBothBinaryByteOrders) {
  const ScopedPointCloudTempDirectory directory;
  for (const auto* format : {"ascii", "binary_little_endian", "binary_big_endian"}) {
    const std::filesystem::path path = directory.path() / (std::string(format) + ".ply");
    PlyTestWriter::Run(path, format, XyzRgbProperties(), XyzRgbRows());
    std::uint64_t skipped = 99;
    const std::shared_ptr<domain::geometry::PointCloud> cloud =
        PointCloudPlyReader::Run(path, &skipped);
    ASSERT_NE(cloud, nullptr) << format;
    ExpectXyzRgbRows(*cloud);
    EXPECT_EQ(skipped, 0u) << format;
  }
}

TEST(PointCloudPlyReader, ReadsPositionsOnly) {
  const ScopedPointCloudTempDirectory directory;
  const std::filesystem::path path = directory.path() / "xyz.ply";
  PlyTestWriter::Run(path, "binary_little_endian",
                     {{"double", "x"}, {"double", "y"}, {"double", "z"}},
                     {{1.0, 2.0, 3.0}, {4.0, 5.0, 6.0}});
  const std::shared_ptr<domain::geometry::PointCloud> cloud = PointCloudPlyReader::Run(path);
  ASSERT_NE(cloud, nullptr);
  ASSERT_EQ(cloud->size(), 2);
  EXPECT_FALSE(cloud->has_colors());
  EXPECT_FALSE(cloud->has_normals());
  EXPECT_EQ(cloud->colors().cols(), 3);
  EXPECT_EQ(cloud->positions()(1, 2), 6.0f);
}

TEST(PointCloudPlyReader, ResolvesPropertyVariants) {
  const ScopedPointCloudTempDirectory directory;
  for (const auto* format : {"ascii", "binary_big_endian"}) {
    const std::filesystem::path floats = directory.path() / (std::string(format) + "_f.ply");
    PlyTestWriter::Run(floats, format,
                       {{"float", "intensity"},
                        {"float", "nz"},
                        {"float", "blue"},
                        {"double", "z"},
                        {"float", "green"},
                        {"float", "red"},
                        {"float", "nx"},
                        {"double", "y"},
                        {"double", "x"},
                        {"float", "ny"}},
                       {{0.7, 2.0, 1.0, 3.0, 0.5, 0.0, 0.0, 2.0, 1.0, 0.0},
                        {0.1, 0.0, 2.0, 6.0, -1.0, 0.25, 0.0, 5.0, 4.0, 0.0}});
    const std::shared_ptr<domain::geometry::PointCloud> cloud = PointCloudPlyReader::Run(floats);
    ASSERT_NE(cloud, nullptr) << format;
    ASSERT_EQ(cloud->size(), 2);
    EXPECT_EQ(cloud->positions().row(0), Eigen::RowVector3f(1.0f, 2.0f, 3.0f));
    EXPECT_EQ(cloud->positions().row(1), Eigen::RowVector3f(4.0f, 5.0f, 6.0f));
    EXPECT_EQ(cloud->colors()(0, 0), 0);
    EXPECT_EQ(cloud->colors()(0, 1), 128);
    EXPECT_EQ(cloud->colors()(0, 2), 255);
    EXPECT_EQ(cloud->colors()(1, 0), 64);
    EXPECT_EQ(cloud->colors()(1, 1), 0);
    EXPECT_EQ(cloud->colors()(1, 2), 255);
    ASSERT_TRUE(cloud->has_normals());
    EXPECT_EQ(cloud->normals().row(0), Eigen::RowVector3f(0.0f, 0.0f, 1.0f));
    EXPECT_EQ(cloud->normals().row(1), Eigen::RowVector3f(0.0f, 0.0f, 0.0f));
  }

  const std::filesystem::path shorts = directory.path() / "ushort.ply";
  PlyTestWriter::Run(shorts, "binary_little_endian",
                     {{"float", "x"},
                      {"float", "y"},
                      {"float", "z"},
                      {"ushort", "r"},
                      {"ushort", "g"},
                      {"ushort", "b"}},
                     {{0.0, 0.0, 0.0, 65535, 257, 0}});
  const std::shared_ptr<domain::geometry::PointCloud> wide = PointCloudPlyReader::Run(shorts);
  ASSERT_NE(wide, nullptr);
  EXPECT_EQ(wide->colors()(0, 0), 255);
  EXPECT_EQ(wide->colors()(0, 1), 1);
  EXPECT_EQ(wide->colors()(0, 2), 0);

  const std::filesystem::path diffuse = directory.path() / "diffuse.ply";
  PlyTestWriter::Run(diffuse, "ascii",
                     {{"float", "x"},
                      {"float", "y"},
                      {"float", "z"},
                      {"uchar", "diffuse_red"},
                      {"uchar", "diffuse_green"},
                      {"uchar", "diffuse_blue"}},
                     {{0.0, 0.0, 0.0, 9, 8, 7}});
  const std::shared_ptr<domain::geometry::PointCloud> named = PointCloudPlyReader::Run(diffuse);
  ASSERT_NE(named, nullptr);
  EXPECT_EQ(named->colors().row(0), (Eigen::Matrix<std::uint8_t, 1, 3>(9, 8, 7)));
}

TEST(PointCloudPlyReader, ReadsTheVerticesOfAMesh) {
  const ScopedPointCloudTempDirectory directory;
  for (const auto* format : {"ascii", "binary_little_endian", "binary_big_endian"}) {
    for (const auto& faces : {PlyTestFaces::kBefore, PlyTestFaces::kAfter}) {
      const std::filesystem::path path =
          directory.path() /
          (std::string(format) + (faces == PlyTestFaces::kBefore ? "_b" : "_a") + ".ply");
      PlyTestWriter::Run(path, format, XyzRgbProperties(), XyzRgbRows(), faces, 4);
      const std::shared_ptr<domain::geometry::PointCloud> cloud = PointCloudPlyReader::Run(path);
      ASSERT_NE(cloud, nullptr) << path;
      ExpectXyzRgbRows(*cloud);
    }
  }
}

TEST(PointCloudPlyReader, DropsNonFinitePoints) {
  const ScopedPointCloudTempDirectory directory;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  for (const auto* format : {"ascii", "binary_little_endian"}) {
    const std::filesystem::path path = directory.path() / (std::string(format) + ".ply");
    PlyTestWriter::Run(path, format, XyzRgbProperties(),
                       {{nan, 0.0, 0.0, 1, 1, 1},
                        {1.0, 2.0, 3.0, 4, 5, 6},
                        {0.0, inf, 0.0, 1, 1, 1},
                        {7.0, 8.0, 9.0, 10, 11, 12}});
    std::uint64_t skipped = 0;
    const std::shared_ptr<domain::geometry::PointCloud> cloud =
        PointCloudPlyReader::Run(path, &skipped);
    ASSERT_NE(cloud, nullptr) << format;
    EXPECT_EQ(skipped, 2u) << format;
    ASSERT_EQ(cloud->size(), 2);
    EXPECT_EQ(cloud->positions().row(0), Eigen::RowVector3f(1.0f, 2.0f, 3.0f));
    EXPECT_EQ(cloud->colors().row(1), (Eigen::Matrix<std::uint8_t, 1, 3>(10, 11, 12)));
  }
}

TEST(PointCloudPlyReader, RejectsMalformedFiles) {
  const ScopedPointCloudTempDirectory directory;
  EXPECT_EQ(PointCloudPlyReader::Run(directory.path() / "missing.ply"), nullptr);

  const std::filesystem::path text = directory.path() / "text.ply";
  std::ofstream(text) << "not a ply file\n";
  EXPECT_EQ(PointCloudPlyReader::Run(text), nullptr);

  const std::filesystem::path no_z = directory.path() / "no_z.ply";
  PlyTestWriter::Run(no_z, "ascii", {{"float", "x"}, {"float", "y"}}, {{1.0, 2.0}});
  EXPECT_EQ(PointCloudPlyReader::Run(no_z), nullptr);

  const std::filesystem::path partial_color = directory.path() / "partial_color.ply";
  PlyTestWriter::Run(partial_color, "ascii",
                     {{"float", "x"}, {"float", "y"}, {"float", "z"}, {"uchar", "red"}},
                     {{1.0, 2.0, 3.0, 4}});
  EXPECT_EQ(PointCloudPlyReader::Run(partial_color), nullptr);

  const std::filesystem::path truncated = directory.path() / "truncated.ply";
  PlyTestWriter::Run(truncated, "binary_little_endian", XyzRgbProperties(), XyzRgbRows());
  std::filesystem::resize_file(truncated, std::filesystem::file_size(truncated) - 5);
  EXPECT_EQ(PointCloudPlyReader::Run(truncated), nullptr);

  const std::filesystem::path short_ascii = directory.path() / "short.ply";
  PlyTestWriter::Run(short_ascii, "ascii", XyzRgbProperties(), XyzRgbRows());
  std::filesystem::resize_file(short_ascii, std::filesystem::file_size(short_ascii) - 8);
  EXPECT_EQ(PointCloudPlyReader::Run(short_ascii), nullptr);
  const std::filesystem::path word = directory.path() / "word.ply";
  std::ofstream(word) << "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\n"
                         "property float y\nproperty float z\nend_header\n1 two 3\n";
  EXPECT_EQ(PointCloudPlyReader::Run(word), nullptr);
}

TEST(PointCloudPlyReader, DecodesEveryScalarType) {
  const ScopedPointCloudTempDirectory directory;
  const std::vector<PlyTestProperty> properties = {
      {"char", "x"},       {"short", "y"},     {"int", "z"},          {"uint8", "red"},
      {"uint16", "green"}, {"uint32", "blue"}, {"int8", "intensity"}, {"int16", "ring"},
      {"float32", "nx"},   {"float64", "ny"},  {"double", "nz"}};
  const std::vector<std::vector<double>> rows = {
      {-5, -300, -70000, 7, 514, 300, -2, -9, 0.0, 3.0, 4.0},
      {127, 32767, 2147483647, 255, 65535, 0, 1, 1, 1.0, 0.0, 0.0}};
  for (const auto* format : {"ascii", "binary_little_endian", "binary_big_endian"}) {
    const std::filesystem::path path = directory.path() / (std::string(format) + ".ply");
    {
      std::ofstream stream(path, std::ios::binary);
      stream << std::setprecision(17);
      stream << "ply\nformat " << format << " 1.0\nelement edge 2\n"
             << "property list ushort uint vertex_index\nelement vertex 2\n";
      for (const auto& property : properties) {
        stream << "property " << property.type << " " << property.name << "\n";
      }
      stream << "end_header\n";
      const bool is_ascii = std::string(format) == "ascii";
      const bool is_big = std::string(format) == "binary_big_endian";
      for (int edge = 0; edge < 2; ++edge) {
        if (is_ascii) {
          stream << "2 0 1\n";
        } else {
          PlyTestWriter::WriteBinary(&stream, "ushort", 2, is_big);
          PlyTestWriter::WriteBinary(&stream, "uint", 0, is_big);
          PlyTestWriter::WriteBinary(&stream, "uint", 1, is_big);
        }
      }
      for (const auto& row : rows) {
        for (std::size_t index = 0; index < row.size(); ++index) {
          if (is_ascii) {
            stream << (index == 0 ? "" : " ") << row[index];
          } else {
            PlyTestWriter::WriteBinary(&stream, properties[index].type, row[index], is_big);
          }
        }
        if (is_ascii) {
          stream << "\n";
        }
      }
    }
    const std::shared_ptr<domain::geometry::PointCloud> cloud = PointCloudPlyReader::Run(path);
    ASSERT_NE(cloud, nullptr) << format;
    ASSERT_EQ(cloud->size(), 2) << format;
    EXPECT_EQ(cloud->positions().row(0), Eigen::RowVector3f(-5.0f, -300.0f, -70000.0f)) << format;
    EXPECT_EQ(cloud->positions().row(1), Eigen::RowVector3f(127.0f, 32767.0f, 2147483647.0f));
    EXPECT_EQ(cloud->colors().row(0), (Eigen::Matrix<std::uint8_t, 1, 3>(7, 2, 255))) << format;
    EXPECT_EQ(cloud->colors().row(1), (Eigen::Matrix<std::uint8_t, 1, 3>(255, 255, 0))) << format;
    EXPECT_TRUE(cloud->normals().row(0).isApprox(Eigen::RowVector3f(0.0f, 0.6f, 0.8f))) << format;
  }
}

TEST(PointCloudPlyReader, DecodesEachScalarTypeName) {
  const ScopedPointCloudTempDirectory directory;
  const std::vector<std::pair<std::string, double>> types = {
      {"char", -100},   {"int8", -100},    {"uchar", 200},         {"uint8", 200},
      {"short", -3000}, {"int16", -3000},  {"ushort", 60000},      {"uint16", 60000},
      {"int", -70000},  {"int32", -70000}, {"uint", 3000000000.0}, {"uint32", 3000000000.0},
      {"float", 0.5},   {"float32", 0.5},  {"double", -0.25},      {"float64", -0.25}};
  for (const auto& [type, value] : types) {
    for (const auto* format : {"ascii", "binary_little_endian", "binary_big_endian"}) {
      const std::filesystem::path path = directory.path() / (type + "_" + format + ".ply");
      PlyTestWriter::Run(path, format, {{type, "x"}, {"float", "y"}, {"float", "z"}},
                         {{value, 1, 2}});
      const std::shared_ptr<domain::geometry::PointCloud> cloud = PointCloudPlyReader::Run(path);
      ASSERT_NE(cloud, nullptr) << type << " " << format;
      ASSERT_EQ(cloud->size(), 1) << type << " " << format;
      EXPECT_EQ(cloud->positions().row(0),
                Eigen::RowVector3f(static_cast<float>(value), 1.0f, 2.0f))
          << type << " " << format;
    }
  }
  const ScopedPointCloudTempDirectory scratch;
  std::ofstream stream(scratch.path() / "unknown.bin", std::ios::binary);
  EXPECT_NONFATAL_FAILURE(PlyTestWriter::WriteBinary(&stream, "half", 1.0, false),
                          "PlyTestWriter has no scalar type 'half'");
}

static std::filesystem::path WritePlyText(const std::filesystem::path& directory,
                                          const std::string& name, const std::string& text) {
  const std::filesystem::path path = directory / name;
  std::ofstream(path, std::ios::binary) << text;
  return path;
}

TEST(PointCloudPlyReader, FailsFastOnMalformedCountsAndBodies) {
  const ScopedPointCloudTempDirectory directory;
  const std::string xyz = "property float x\nproperty float y\nproperty float z\n";
  for (const auto* format : {"ascii", "binary_little_endian"}) {
    const std::string head = "ply\nformat " + std::string(format) + " 1.0\n";
    EXPECT_EQ(PointCloudPlyReader::Run(
                  WritePlyText(directory.path(), "junk.ply",
                               head + "element junk 18446744073709551615\nelement vertex 1\n" +
                                   xyz + "end_header\n1 2 3\n")),
              nullptr)
        << format;
    EXPECT_EQ(PointCloudPlyReader::Run(WritePlyText(
                  directory.path(), "huge_vertex.ply",
                  head + "element vertex 1000000000000\n" + xyz + "end_header\n1 2 3\n")),
              nullptr)
        << format;
    EXPECT_EQ(PointCloudPlyReader::Run(
                  WritePlyText(directory.path(), "huge_face.ply",
                               head +
                                   "element face 99999999999\nproperty list uchar int "
                                   "vertex_indices\nelement vertex 1\n" +
                                   xyz + "end_header\n3 0 1 2\n1 2 3\n")),
              nullptr)
        << format;
    EXPECT_EQ(
        PointCloudPlyReader::Run(WritePlyText(directory.path(), "no_body.ply",
                                              head + "element vertex 3\n" + xyz + "end_header\n")),
        nullptr)
        << format;
    const std::shared_ptr<domain::geometry::PointCloud> empty =
        PointCloudPlyReader::Run(WritePlyText(directory.path(), "empty.ply",
                                              head + "element vertex 0\n" + xyz + "end_header\n"));
    ASSERT_NE(empty, nullptr) << format;
    EXPECT_EQ(empty->size(), 0) << format;
    EXPECT_EQ(PointCloudPlyReader::Run(
                  WritePlyText(directory.path(), "half.ply",
                               head + "element vertex 1\nproperty half x\nproperty float y\n"
                                      "property float z\nend_header\n1 2 3\n")),
              nullptr)
        << format;
  }
  for (const auto* token : {"4.5", "nan", "inf"}) {
    EXPECT_EQ(PointCloudPlyReader::Run(
                  WritePlyText(directory.path(), "fraction.ply",
                               "ply\nformat ascii 1.0\nelement vertex 1\n" + xyz +
                                   "property uchar red\nproperty uchar green\nproperty uchar "
                                   "blue\nend_header\n1 2 3 " +
                                   token + " 0 0\n")),
              nullptr)
        << token;
  }

  const std::filesystem::path valid = directory.path() / "valid.ply";
  PlyTestWriter::Run(valid, "binary_little_endian", XyzRgbProperties(), XyzRgbRows(),
                     PlyTestFaces::kBefore, 3);
  std::string bytes;
  {
    std::ifstream stream(valid, std::ios::binary);
    bytes.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
  }
  const std::filesystem::path probe = directory.path() / "probe.ply";
  for (std::size_t length = 0; length < bytes.size(); ++length) {
    WritePlyText(directory.path(), "probe.ply", bytes.substr(0, length));
    const std::shared_ptr<domain::geometry::PointCloud> cloud = PointCloudPlyReader::Run(probe);
    EXPECT_EQ(cloud, nullptr) << "truncated to " << length;
  }
  std::mt19937 engine(11);
  for (int trial = 0; trial < 400; ++trial) {
    std::string mutated = bytes;
    const int flips = 1 + static_cast<int>(engine() % 4);
    for (int flip = 0; flip < flips; ++flip) {
      mutated[engine() % mutated.size()] = static_cast<char>(engine() & 0xff);
    }
    WritePlyText(directory.path(), "probe.ply", mutated);
    const std::shared_ptr<domain::geometry::PointCloud> cloud = PointCloudPlyReader::Run(probe);
    if (cloud != nullptr) {
      EXPECT_TRUE(cloud->IsValid()) << "trial " << trial;
    }
  }
}

}  // namespace phase::core::io
