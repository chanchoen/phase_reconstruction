#include "core/io/ply/ply_content_kind_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "core/io/json/json_document_reader.h"
#include "core/io/ply/ply_header_reader.h"
#include "core/io/ply/splat_ply_writer.h"
#include "point_cloud_test_support.h"

namespace phase::core::io {

using test_support::PlyTestProperty;
using test_support::PlyTestWriter;
using test_support::ScopedPointCloudTempDirectory;

static PlyContentKind KindOf(const std::filesystem::path& path) {
  const std::optional<PlyHeader> header = PlyHeaderReader::Run(path);
  EXPECT_TRUE(header.has_value()) << path;
  return header ? PlyContentKindCalculator::Run(*header) : PlyContentKind::kUnsupported;
}

static std::string KindName(PlyContentKind kind) {
  switch (kind) {
    case PlyContentKind::kSplats:
      return "splats";
    case PlyContentKind::kPoints:
      return "points";
    case PlyContentKind::kUnsupported:
      return "unsupported";
  }
  return "?";
}

TEST(PlyContentKindCalculator, TellsSplatsFromPoints) {
  const ScopedPointCloudTempDirectory directory;
  domain::splat::GaussianSet splats;
  splats.set_sh_degree(0);
  splats.positions() = Eigen::MatrixXf::Zero(2, 3);
  splats.log_scales() = Eigen::MatrixXf::Zero(2, 3);
  splats.rotations() = Eigen::MatrixXf::Zero(2, 4);
  splats.rotations().col(0).setOnes();
  splats.logit_opacities() = Eigen::VectorXf::Zero(2);
  splats.sh_coefficients() = Eigen::MatrixXf::Zero(2, 3);
  const std::filesystem::path splat_path = directory.path() / "splats.ply";
  ASSERT_TRUE(SplatPlyWriter::Run(splats, splat_path));
  EXPECT_EQ(KindOf(splat_path), PlyContentKind::kSplats);

  const std::filesystem::path cloud_path = directory.path() / "cloud.ply";
  PlyTestWriter::Run(cloud_path, "ascii",
                     {{"float", "x"},
                      {"float", "y"},
                      {"float", "z"},
                      {"float", "nx"},
                      {"float", "ny"},
                      {"float", "nz"}},
                     {{0, 0, 0, 0, 0, 1}});
  EXPECT_EQ(KindOf(cloud_path), PlyContentKind::kPoints);

  const std::filesystem::path partial_path = directory.path() / "partial.ply";
  PlyTestWriter::Run(
      partial_path, "binary_little_endian",
      {{"float", "x"}, {"float", "y"}, {"float", "z"}, {"float", "f_dc_0"}, {"float", "opacity"}},
      {{0, 0, 0, 0, 0}});
  EXPECT_EQ(KindOf(partial_path), PlyContentKind::kPoints);

  const std::filesystem::path flat_path = directory.path() / "flat.ply";
  PlyTestWriter::Run(flat_path, "ascii", {{"float", "x"}, {"float", "y"}}, {{0, 0}});
  EXPECT_EQ(KindOf(flat_path), PlyContentKind::kUnsupported);

  PlyHeader no_vertex;
  PlyElement face;
  face.set_name("face");
  face.set_count(3);
  no_vertex.elements().push_back(face);
  EXPECT_EQ(PlyContentKindCalculator::Run(no_vertex), PlyContentKind::kUnsupported);
}

TEST(PlyContentKindCalculator, ClassifiesEverySharedFixtureLikeTheDropDetector) {
  const std::filesystem::path fixtures = std::filesystem::path(__FILE__).parent_path() /
                                         "../../../../fixtures/ply_content_kind_cases.json";
  std::ifstream file(fixtures, std::ios::binary);
  ASSERT_TRUE(file) << fixtures;
  std::ostringstream text;
  text << file.rdbuf();
  const std::optional<JsonValue> document = JsonDocumentReader::Run(text.str());
  ASSERT_TRUE(document.has_value());
  const JsonValue* cases = document->Find("cases");
  ASSERT_NE(cases, nullptr);
  ASSERT_GE(cases->elements().size(), 10u);
  const ScopedPointCloudTempDirectory directory;
  for (const auto& entry : cases->elements()) {
    const std::string name = entry.Find("name")->text();
    std::string header = entry.Find("header")->text();
    for (std::size_t at = header.find("<FF>"); at != std::string::npos; at = header.find("<FF>")) {
      header.replace(at, 4, std::string(1, static_cast<char>(0xFF)));
    }
    const std::filesystem::path path = directory.path() / (name + ".ply");
    std::ofstream(path, std::ios::binary) << header;
    const std::optional<PlyHeader> parsed = PlyHeaderReader::Run(path);
    const PlyContentKind kind =
        parsed.has_value() ? PlyContentKindCalculator::Run(*parsed) : PlyContentKind::kUnsupported;
    EXPECT_EQ(KindName(kind), entry.Find("kind")->text()) << name;
  }
}

}  // namespace phase::core::io
