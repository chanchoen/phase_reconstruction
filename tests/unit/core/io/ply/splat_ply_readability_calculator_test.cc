#include "core/io/ply/splat_ply_readability_calculator.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>
#include <vector>

#include "core/io/ply/point_cloud_test_support.h"
#include "core/io/ply/splat_ply_reader.h"
#include "core/io/ply/splat_ply_writer.h"

namespace phase::core::io {

using test_support::PlyTestFaces;
using test_support::PlyTestProperty;
using test_support::PlyTestWriter;
using test_support::ScopedPointCloudTempDirectory;

static bool ReadableAndAgrees(const std::filesystem::path& path) {
  const std::optional<PlyHeader> header = PlyHeaderReader::Run(path);
  EXPECT_TRUE(header.has_value()) << path;
  if (!header) {
    return false;
  }
  const bool is_readable =
      SplatPlyReadabilityCalculator::Run(*header, std::filesystem::file_size(path));
  EXPECT_EQ(is_readable, SplatPlyReader::Run(path) != nullptr) << path;
  return is_readable;
}

static std::vector<PlyTestProperty> SplatProperties(int rest_count) {
  std::vector<PlyTestProperty> properties;
  for (const auto* name : {"x", "y", "z", "f_dc_0", "f_dc_1", "f_dc_2", "opacity", "scale_0",
                           "scale_1", "scale_2", "rot_0", "rot_1", "rot_2", "rot_3"}) {
    properties.push_back({"float", name});
  }
  for (int rest = 0; rest < rest_count; ++rest) {
    properties.push_back({"float", "f_rest_" + std::to_string(rest)});
  }
  return properties;
}

static std::vector<std::vector<double>> SplatRows(int rest_count) {
  std::vector<double> row(14 + static_cast<std::size_t>(rest_count), 0.0);
  row[10] = 1.0;
  return {row, row};
}

TEST(SplatPlyReadabilityCalculator, AcceptsWhatSplatFileReads) {
  const ScopedPointCloudTempDirectory directory;
  domain::splat::GaussianSet splats;
  splats.set_sh_degree(1);
  splats.positions() = Eigen::MatrixXf::Zero(2, 3);
  splats.log_scales() = Eigen::MatrixXf::Zero(2, 3);
  splats.rotations() = Eigen::MatrixXf::Zero(2, 4);
  splats.rotations().col(0).setOnes();
  splats.logit_opacities() = Eigen::VectorXf::Zero(2);
  splats.sh_coefficients() = Eigen::MatrixXf::Zero(2, 12);
  const std::filesystem::path written = directory.path() / "written.ply";
  ASSERT_TRUE(SplatPlyWriter::Run(splats, written));
  EXPECT_TRUE(ReadableAndAgrees(written));

  for (const auto& rest_count : {0, 9, 24, 45}) {
    const std::filesystem::path path =
        directory.path() / ("rest_" + std::to_string(rest_count) + ".ply");
    PlyTestWriter::Run(path, "binary_little_endian", SplatProperties(rest_count),
                       SplatRows(rest_count));
    EXPECT_TRUE(ReadableAndAgrees(path)) << rest_count;
  }
  const std::filesystem::path faces_after = directory.path() / "faces_after.ply";
  PlyTestWriter::Run(faces_after, "binary_little_endian", SplatProperties(0), SplatRows(0),
                     PlyTestFaces::kAfter);
  EXPECT_TRUE(ReadableAndAgrees(faces_after));
}

static std::filesystem::path WriteSplatPly(const std::filesystem::path& directory,
                                           const std::string& name, const std::string& format,
                                           const std::vector<PlyTestProperty>& properties,
                                           const std::vector<std::vector<double>>& rows,
                                           PlyTestFaces faces = PlyTestFaces::kNone) {
  const std::filesystem::path path = directory / name;
  PlyTestWriter::Run(path, format, properties, rows, faces);
  return path;
}

TEST(SplatPlyReadabilityCalculator, RefusesWhatSplatFileRefuses) {
  const ScopedPointCloudTempDirectory directory;
  EXPECT_FALSE(ReadableAndAgrees(
      WriteSplatPly(directory.path(), "ascii.ply", "ascii", SplatProperties(0), SplatRows(0))));
  EXPECT_FALSE(ReadableAndAgrees(WriteSplatPly(directory.path(), "big.ply", "binary_big_endian",
                                               SplatProperties(0), SplatRows(0))));
  EXPECT_FALSE(
      ReadableAndAgrees(WriteSplatPly(directory.path(), "partial.ply", "binary_little_endian",
                                      {{"float", "x"},
                                       {"float", "y"},
                                       {"float", "z"},
                                       {"float", "f_dc_0"},
                                       {"float", "opacity"},
                                       {"float", "scale_0"},
                                       {"float", "rot_0"}},
                                      {{0, 0, 0, 0, 0, 0, 1}})));
  EXPECT_FALSE(ReadableAndAgrees(WriteSplatPly(
      directory.path(), "rest_3.ply", "binary_little_endian", SplatProperties(3), SplatRows(3))));
  EXPECT_FALSE(
      ReadableAndAgrees(WriteSplatPly(directory.path(), "faces_before.ply", "binary_little_endian",
                                      SplatProperties(0), SplatRows(0), PlyTestFaces::kBefore)));
  EXPECT_FALSE(ReadableAndAgrees(WriteSplatPly(directory.path(), "empty.ply",
                                               "binary_little_endian", SplatProperties(0), {})));
  const std::filesystem::path truncated = WriteSplatPly(
      directory.path(), "truncated.ply", "binary_little_endian", SplatProperties(0), SplatRows(0));
  std::filesystem::resize_file(truncated, std::filesystem::file_size(truncated) - 4);
  EXPECT_FALSE(ReadableAndAgrees(truncated));
}

}  // namespace phase::core::io
