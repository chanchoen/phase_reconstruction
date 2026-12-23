#include "core/io/ply/splat_ply_writer.h"

#include <gtest/gtest.h>

#include <cstring>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "core/io/ply/splat_io_test_support.h"
#include "core/io/ply/splat_ply_reader.h"

namespace phase::core::io {

using domain::splat::GaussianSet;
using test_support::GenerateSyntheticGaussianSet;
using test_support::ScopedTempDirectory;

struct MinimalPly {
  std::vector<std::string> header_lines;
  std::vector<std::string> property_names;
  std::vector<float> values;
};

static MinimalPly ParseMinimalPly(const std::vector<char>& bytes) {
  MinimalPly ply;
  const std::string text(bytes.begin(), bytes.end());
  const std::string terminator = "end_header\n";
  const std::size_t header_end = text.find(terminator) + terminator.size();
  std::istringstream header(text.substr(0, header_end));
  std::string line;
  while (std::getline(header, line)) {
    ply.header_lines.push_back(line);
    std::istringstream tokens(line);
    std::string keyword, type, name;
    tokens >> keyword >> type >> name;
    if (keyword == "property") {
      EXPECT_EQ(type, "float");
      ply.property_names.push_back(name);
    }
  }
  const std::size_t float_count = (bytes.size() - header_end) / sizeof(float);
  ply.values.resize(float_count);
  std::memcpy(ply.values.data(), bytes.data() + header_end, float_count * sizeof(float));
  return ply;
}

static void ExpectBitExact(const GaussianSet& expected, const GaussianSet& actual) {
  ASSERT_EQ(expected.sh_degree(), actual.sh_degree());
  ASSERT_EQ(expected.size(), actual.size());
  EXPECT_TRUE((expected.positions().array() == actual.positions().array()).all());
  EXPECT_TRUE((expected.log_scales().array() == actual.log_scales().array()).all());
  EXPECT_TRUE((expected.rotations().array() == actual.rotations().array()).all());
  EXPECT_TRUE((expected.logit_opacities().array() == actual.logit_opacities().array()).all());
  EXPECT_TRUE((expected.sh_coefficients().array() == actual.sh_coefficients().array()).all());
}

class SplatPlyWriterTest : public ::testing::TestWithParam<int> {};

TEST_P(SplatPlyWriterTest, ReadBackIsBitExact) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "scene.ply";
  const GaussianSet gaussians = GenerateSyntheticGaussianSet(100, GetParam(), 7u + GetParam());

  ASSERT_TRUE(SplatPlyWriter::Run(gaussians, path));
  const std::shared_ptr<GaussianSet> read = SplatPlyReader::Run(path);

  ASSERT_NE(read, nullptr);
  ExpectBitExact(gaussians, *read);
}

INSTANTIATE_TEST_SUITE_P(ShDegrees, SplatPlyWriterTest, ::testing::Values(0, 1, 2, 3));

TEST(SplatPlyWriter, WritesCanonicalHeaderAndChannelMajorRest) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "single.ply";
  GaussianSet gaussians = GenerateSyntheticGaussianSet(1, 3, 11u);
  for (int coefficient = 0; coefficient < 16; ++coefficient) {
    for (int channel = 0; channel < 3; ++channel) {
      gaussians.sh_coefficients()(0, coefficient * 3 + channel) =
          static_cast<float>(100 * channel + coefficient);
    }
  }

  ASSERT_TRUE(SplatPlyWriter::Run(gaussians, path));
  const MinimalPly ply = ParseMinimalPly(test_support::ReadAllBytes(path));

  ASSERT_GE(ply.header_lines.size(), 3u);
  EXPECT_EQ(ply.header_lines[0], "ply");
  EXPECT_EQ(ply.header_lines[1], "format binary_little_endian 1.0");
  EXPECT_EQ(ply.header_lines[2], "element vertex 1");
  std::vector<std::string> canonical = {"x",  "y",      "z",      "nx",    "ny",
                                        "nz", "f_dc_0", "f_dc_1", "f_dc_2"};
  for (int rest = 0; rest < 45; ++rest) {
    canonical.push_back("f_rest_" + std::to_string(rest));
  }
  for (const auto* name :
       {"opacity", "scale_0", "scale_1", "scale_2", "rot_0", "rot_1", "rot_2", "rot_3"}) {
    canonical.push_back(name);
  }
  ASSERT_EQ(ply.property_names, canonical);
  ASSERT_EQ(ply.values.size(), canonical.size());

  std::map<std::string, float> by_name;
  for (std::size_t index = 0; index < canonical.size(); ++index) {
    by_name[canonical[index]] = ply.values[index];
  }
  for (int channel = 0; channel < 3; ++channel) {
    EXPECT_EQ(by_name["f_dc_" + std::to_string(channel)], static_cast<float>(100 * channel));
    for (int rest = 0; rest < 15; ++rest) {
      EXPECT_EQ(by_name["f_rest_" + std::to_string(channel * 15 + rest)],
                static_cast<float>(100 * channel + rest + 1))
          << "channel " << channel << " rest coefficient " << rest;
    }
  }
  EXPECT_EQ(by_name["nx"], 0.0f);
  EXPECT_EQ(by_name["ny"], 0.0f);
  EXPECT_EQ(by_name["nz"], 0.0f);
  EXPECT_EQ(by_name["x"], gaussians.positions()(0, 0));
  EXPECT_EQ(by_name["z"], gaussians.positions()(0, 2));
  EXPECT_EQ(by_name["opacity"], gaussians.logit_opacities()(0));
  EXPECT_EQ(by_name["scale_1"], gaussians.log_scales()(0, 1));
  EXPECT_EQ(by_name["rot_0"], gaussians.rotations()(0, 0));
  EXPECT_EQ(by_name["rot_3"], gaussians.rotations()(0, 3));
}

TEST(SplatPlyWriter, WritesNoRestPropertiesForDegreeZero) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "dc_only.ply";

  ASSERT_TRUE(SplatPlyWriter::Run(GenerateSyntheticGaussianSet(3, 0, 5u), path));
  const MinimalPly ply = ParseMinimalPly(test_support::ReadAllBytes(path));

  EXPECT_EQ(ply.property_names.size(), 17u);
  EXPECT_EQ(ply.values.size(), 3u * 17u);
}

TEST(SplatPlyWriter, RejectsInvalidOrEmptySet) {
  const ScopedTempDirectory directory;
  GaussianSet inconsistent = GenerateSyntheticGaussianSet(4, 2, 3u);
  inconsistent.set_sh_degree(3);

  EXPECT_FALSE(SplatPlyWriter::Run(inconsistent, directory.path() / "bad.ply"));
  EXPECT_FALSE(
      SplatPlyWriter::Run(GenerateSyntheticGaussianSet(0, 1, 3u), directory.path() / "empty.ply"));
}

TEST(SplatPlyWriter, ReturnsFalseForUnwritablePath) {
  const ScopedTempDirectory directory;

  EXPECT_FALSE(SplatPlyWriter::Run(GenerateSyntheticGaussianSet(2, 0, 3u),
                                   directory.path() / "missing_directory" / "scene.ply"));
}

}  // namespace phase::core::io
