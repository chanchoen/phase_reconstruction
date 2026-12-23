#include "infrastructure/splat/training/splat_contribution_pass_with_vulkan.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

#include "core/geometry/splatting/gaussian_ray_frame_calculator.h"
#include "domain/splat/splat_contribution_row_data.h"
#include "domain/splat/splat_contributions.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"
#include "infrastructure/splat/training/splat_raster_test_support.h"
#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"

namespace phase::infrastructure::splat {

using domain::splat::SplatContributionRowData;
using domain::splat::SplatContributions;

class SplatContributionPassWithVulkanTest : public test_support::SplatRasterTestFixture {};

TEST_F(SplatContributionPassWithVulkanTest, ContributionsMatchTheCpuReferenceInAnyChunking) {
  SplatRasterResourcesWithVulkan resources(*device_);
  SplatContributionPassWithVulkan contribution(*device_, resources);
  const std::unique_ptr<SplatPreparationPassWithVulkan> prepared = Prepare();
  const LabelImage labels = MakeLabels();
  const SplatContributions actual = contribution.Run(
      *prepared, settings_, gaussians_.size(), labels, SplatContributionRowData(), kWeightBytes_);
  infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
  const std::shared_ptr<SplatContributions> reference =
      cpu.Contributions(gaussians_, camera_, settings_, labels, SplatContributionRowData());
  ASSERT_NE(reference, nullptr);
  EXPECT_LE((reference->alpha() - actual.alpha()).cwiseAbs().maxCoeff(), kImageTolerance_);
  EXPECT_LE(RelativeDifference(reference->expected_depth(), actual.expected_depth()), 1e-4f);
  ASSERT_EQ(actual.total_weight().size(), gaussians_.size());
  ASSERT_EQ(actual.label_weights().size(), static_cast<std::size_t>(gaussians_.size()));
  EXPECT_LE(RelativeDifference(reference->total_weight(), actual.total_weight()), 1e-4f);
  const float weight_scale = reference->total_weight().maxCoeff();
  ASSERT_GT(weight_scale, 0.0f);
  float worst_label_difference = 0.0f;
  const std::vector<std::map<std::uint32_t, float>>& reference_label_weights =
      reference->label_weights();
  const std::vector<std::map<std::uint32_t, float>>& actual_label_weights = actual.label_weights();
  for (std::size_t row = 0; row < actual_label_weights.size(); ++row) {
    std::map<std::uint32_t, float> differences;
    for (const auto& entry : reference_label_weights[row]) {
      differences[entry.first] += entry.second;
    }
    for (const auto& entry : actual_label_weights[row]) {
      differences[entry.first] -= entry.second;
    }
    for (const auto& entry : differences) {
      worst_label_difference = std::max(worst_label_difference, std::abs(entry.second));
    }
  }
  EXPECT_LE(worst_label_difference / weight_scale, 1e-4f);

  const SplatContributions chunked = contribution.Run(*prepared, settings_, gaussians_.size(),
                                                      labels, SplatContributionRowData(), 1);
  EXPECT_TRUE(IsSameMatrix(actual.alpha(), chunked.alpha()));
  EXPECT_TRUE(IsSameMatrix(actual.expected_depth(), chunked.expected_depth()));
  EXPECT_TRUE(IsSameMatrix(actual.total_weight(), chunked.total_weight()));
  EXPECT_EQ(actual.label_weights(), chunked.label_weights());

  const SplatContributions depth_only =
      contribution.Run(*prepared, settings_, gaussians_.size(), LabelImage(),
                       SplatContributionRowData(), kWeightBytes_);
  EXPECT_TRUE(IsSameMatrix(actual.expected_depth(), depth_only.expected_depth()));
  EXPECT_TRUE(depth_only.label_weights().empty());
  EXPECT_THROW(contribution.Run(*prepared, settings_, gaussians_.size(), LabelImage::Zero(3, 3),
                                SplatContributionRowData(), kWeightBytes_),
               std::invalid_argument);
}

TEST_F(SplatContributionPassWithVulkanTest, RayDepthMatchesTheCpuReference) {
  SplatRasterResourcesWithVulkan resources(*device_);
  SplatContributionPassWithVulkan contribution(*device_, resources);
  const std::unique_ptr<SplatPreparationPassWithVulkan> prepared = Prepare();
  SplatContributionRowData frames =
      core::geometry::GaussianRayFrameCalculator::Run(gaussians_, camera_);
  const SplatContributions actual = contribution.Run(*prepared, settings_, gaussians_.size(),
                                                     LabelImage(), frames, kWeightBytes_);
  infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
  const std::shared_ptr<SplatContributions> reference =
      cpu.Contributions(gaussians_, camera_, settings_, LabelImage(), frames);
  ASSERT_NE(reference, nullptr);
  ASSERT_GT(reference->ray_median_depth().maxCoeff(), 0.0f);
  EXPECT_LE(RelativeDifference(reference->ray_median_depth(), actual.ray_median_depth()), 1e-3f);
  EXPECT_LE(RelativeDifference(reference->expected_depth(), actual.expected_depth()), 1e-4f)
      << "the centre depth plane is unchanged";
  const SplatContributions without =
      contribution.Run(*prepared, settings_, gaussians_.size(), LabelImage(),
                       SplatContributionRowData(), kWeightBytes_);
  EXPECT_EQ(without.ray_median_depth().size(), 0) << "no frames, no ray depth";
  EXPECT_EQ(without.dominant_label().size(), 0) << "no row labels, no dominant label";
  frames.ray_frames().conservativeResize(gaussians_.size() + 1, 9);
  EXPECT_THROW(contribution.Run(*prepared, settings_, gaussians_.size(), LabelImage(), frames,
                                kWeightBytes_),
               std::invalid_argument);
}

TEST_F(SplatContributionPassWithVulkanTest, DominantRowLabelMatchesTheCpuReference) {
  SplatRasterResourcesWithVulkan resources(*device_);
  SplatContributionPassWithVulkan contribution(*device_, resources);
  const std::unique_ptr<SplatPreparationPassWithVulkan> prepared = Prepare();
  SplatContributionRowData labels;
  labels.row_labels().resize(gaussians_.size());
  for (Eigen::Index row = 0; row < gaussians_.size(); ++row) {
    labels.row_labels()(row) = static_cast<int>(row % 3);
  }
  const SplatContributions actual = contribution.Run(*prepared, settings_, gaussians_.size(),
                                                     LabelImage(), labels, kWeightBytes_);
  infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
  const std::shared_ptr<SplatContributions> reference =
      cpu.Contributions(gaussians_, camera_, settings_, LabelImage(), labels);
  ASSERT_NE(reference, nullptr);
  ASSERT_GT(reference->dominant_weight().maxCoeff(), 0.0f);
  EXPECT_LE((reference->dominant_weight() - actual.dominant_weight()).cwiseAbs().maxCoeff(),
            kImageTolerance_);
  Eigen::Index differing = 0;
  for (Eigen::Index pixel = 0; pixel < actual.dominant_label().size(); ++pixel) {
    differing +=
        actual.dominant_label().data()[pixel] != reference->dominant_label().data()[pixel] ? 1 : 0;
  }
  EXPECT_LE(differing, actual.dominant_label().size() / 100) << "ties may fall either way";
  labels.row_labels().conservativeResize(gaussians_.size() + 1);
  EXPECT_THROW(contribution.Run(*prepared, settings_, gaussians_.size(), LabelImage(), labels,
                                kWeightBytes_),
               std::invalid_argument);
}

}  // namespace phase::infrastructure::splat
