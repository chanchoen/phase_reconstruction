#include "infrastructure/splat/training/splat_structure_scorer_with_vulkan.h"

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/splat/training/splat_densify_kernels.h"
#include "infrastructure/vulkan/memory/vulkan_allocator.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"
#include "infrastructure/vulkan/vulkan_test_support.h"
#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::splat {

class SplatStructureScorerWithVulkanTest : public ::testing::Test {
 protected:
  static constexpr int kRows_ = 128;
  static constexpr int kCols_ = 128;
  static constexpr int kStripeWidth_ = 4;
  static constexpr std::size_t kGaussianCount_ = 4;
  static constexpr std::size_t kDrawn_ = 0;
  static constexpr std::size_t kNotDrawn_ = 1;
  static constexpr std::size_t kTransparent_ = 2;
  static constexpr std::size_t kBehindTheCamera_ = 3;
  static constexpr std::size_t kEtaTotalColumn_ = 2;
  static constexpr std::size_t kEtaHighColumn_ = 3;
  static constexpr std::size_t kEtaLowColumn_ = 4;
  static constexpr std::size_t kEtaMaxColumn_ = 5;
  static constexpr std::size_t kAxisCount_ = 3;
  static constexpr float kFocal_ = 100.0f;
  static constexpr float kDepth_ = 2.0f;
  static constexpr float kAxisScale_ = 0.2f;
  static constexpr float kOpaqueLogit_ = 2.0f;
  static constexpr float kTransparentLogit_ = -5.0f;
  static constexpr float kPruneVoteEta_ = 0.1f;
  static constexpr float kSplitVoteEta_ = 1.0f;

  void SetUp() override {
    device_ = vulkan::test_support::SharedVulkanRenderDevice();
    if (device_ == nullptr) {
      GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
    }
    transfers_ = std::make_unique<SplatPreparationResourcesWithVulkan>(*device_);
    camera_.set_width(kCols_);
    camera_.set_height(kRows_);
    camera_.set_fx(kFocal_);
    camera_.set_fy(kFocal_);
    camera_.set_cx(0.5f * static_cast<float>(kCols_));
    camera_.set_cy(0.5f * static_cast<float>(kRows_));
    settings_.set_image_width(kCols_);
    settings_.set_image_height(kRows_);
    settings_.set_scores_structure(true);
    parameters_ = BufferOf(Parameters());
    densify_ = BufferOf(EmptyStatistics());
    mean_pixels_ = BufferOf(std::vector<float>(2 * kGaussianCount_, 1.0f));
    sorted_slots_ = BufferOf(std::vector<std::int32_t>{0, -1, 1, 2});
    resident_.set_parameters(&parameters_);
    resident_.set_densify(&densify_);
    resident_.set_count(static_cast<int>(kGaussianCount_));
  }

  void TearDown() override {
    if (device_ != nullptr) {
      EXPECT_EQ(device_->validation_error_count(), 0)
          << vulkan::test_support::ValidationReport(*device_);
    }
  }

  template <typename Value>
  vulkan::VulkanBuffer BufferOf(const std::vector<Value>& values) {
    vulkan::VulkanBuffer buffer(
        device_->allocator(), values.size() * sizeof(Value),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        vulkan::VulkanMemoryKind::kDeviceLocal);
    test_support::WritePreparationValues(*device_, *transfers_, buffer, values);
    return buffer;
  }

  std::vector<float> Score(const std::vector<float>& target_planes,
                           std::uint32_t first_target_plane, int run_count) {
    test_support::WritePreparationValues(*device_, *transfers_, densify_, EmptyStatistics());
    const vulkan::VulkanBuffer target = BufferOf(target_planes);
    {
      SplatStructureScorerWithVulkan scorer(*device_);
      for (int run = 0; run < run_count; ++run) {
        scorer.Run(target, first_target_plane, kRows_, kCols_, resident_, mean_pixels_,
                   sorted_slots_, camera_, settings_);
      }
    }
    return test_support::ReadPreparationValues<float>(
        *device_, *transfers_, densify_, SplatDensifyKernels::kDensifyColumns_ * kGaussianCount_);
  }

  static std::vector<float> EmptyStatistics() {
    return std::vector<float>(SplatDensifyKernels::kDensifyColumns_ * kGaussianCount_, 0.0f);
  }

  static std::vector<float> Parameters() {
    static constexpr std::array<float, kGaussianCount_> kDepths{kDepth_, kDepth_, kDepth_,
                                                                -kDepth_};
    static constexpr std::array<float, kGaussianCount_> kLogits{kOpaqueLogit_, kOpaqueLogit_,
                                                                kTransparentLogit_, kOpaqueLogit_};
    std::vector<float> parameters(VulkanResidentGaussians::kGeometryColumns_ * kGaussianCount_,
                                  0.0f);
    for (std::size_t gaussian = 0; gaussian < kGaussianCount_; ++gaussian) {
      parameters[(VulkanResidentGaussians::kPositionColumn_ + 2) * kGaussianCount_ + gaussian] =
          kDepths[gaussian];
      for (std::size_t axis = 0; axis < kAxisCount_; ++axis) {
        parameters[(VulkanResidentGaussians::kLogScaleColumn_ + axis) * kGaussianCount_ +
                   gaussian] = std::log(kAxisScale_);
      }
      parameters[VulkanResidentGaussians::kRotationColumn_ * kGaussianCount_ + gaussian] = 1.0f;
      parameters[VulkanResidentGaussians::kLogitOpacityColumn_ * kGaussianCount_ + gaussian] =
          kLogits[gaussian];
    }
    return parameters;
  }

  static std::vector<float> TargetPlanes(const std::vector<bool>& striped_planes) {
    const std::size_t pixel_count =
        static_cast<std::size_t>(kRows_) * static_cast<std::size_t>(kCols_);
    std::vector<float> planes(striped_planes.size() * pixel_count, 0.5f);
    for (std::size_t plane = 0; plane < striped_planes.size(); ++plane) {
      if (!striped_planes[plane]) {
        continue;
      }
      for (int x = 0; x < kCols_; ++x) {
        const float value = (x / kStripeWidth_) % 2 == 0 ? 1.0f : 0.0f;
        for (int y = 0; y < kRows_; ++y) {
          planes[plane * pixel_count +
                 static_cast<std::size_t>(x) * static_cast<std::size_t>(kRows_) +
                 static_cast<std::size_t>(y)] = value;
        }
      }
    }
    return planes;
  }

  static float StatisticOf(const std::vector<float>& statistics, std::size_t column,
                           std::size_t gaussian) {
    return statistics[column * kGaussianCount_ + gaussian];
  }

  static void ExpectUnscored(const std::vector<float>& statistics, std::size_t gaussian) {
    for (std::size_t column = kEtaTotalColumn_; column < kEtaMaxColumn_ + kAxisCount_; ++column) {
      EXPECT_EQ(StatisticOf(statistics, column, gaussian), 0.0f)
          << "gaussian " << gaussian << ", column " << column;
    }
  }

  static void ExpectOnlyTheDrawnGaussianScored(const std::vector<float>& statistics) {
    ExpectUnscored(statistics, kNotDrawn_);
    ExpectUnscored(statistics, kTransparent_);
    ExpectUnscored(statistics, kBehindTheCamera_);
  }

  vulkan::VulkanDevice* device_ = nullptr;
  std::unique_ptr<SplatPreparationResourcesWithVulkan> transfers_;
  domain::frame::PinholeCamera camera_;
  domain::splat::RenderSettings settings_;
  vulkan::VulkanBuffer parameters_;
  vulkan::VulkanBuffer densify_;
  vulkan::VulkanBuffer mean_pixels_;
  vulkan::VulkanBuffer sorted_slots_;
  VulkanResidentGaussians resident_;
};

TEST_F(SplatStructureScorerWithVulkanTest, AFlatTargetVotesToPruneADrawnGaussian) {
  const std::vector<float> statistics = Score(TargetPlanes({false, false, false}), 0, 1);
  EXPECT_EQ(StatisticOf(statistics, kEtaTotalColumn_, kDrawn_), 1.0f);
  EXPECT_EQ(StatisticOf(statistics, kEtaHighColumn_, kDrawn_), 0.0f);
  EXPECT_EQ(StatisticOf(statistics, kEtaLowColumn_, kDrawn_), 1.0f);
  for (std::size_t axis = 0; axis < kAxisCount_; ++axis) {
    EXPECT_LT(StatisticOf(statistics, kEtaMaxColumn_ + axis, kDrawn_), kPruneVoteEta_) << axis;
  }
  ExpectOnlyTheDrawnGaussianScored(statistics);
}

TEST_F(SplatStructureScorerWithVulkanTest,
       AStripedTargetVotesToSplitADrawnGaussianWiderThanItsDetail) {
  const std::vector<float> statistics = Score(TargetPlanes({true, true, true}), 0, 1);
  EXPECT_EQ(StatisticOf(statistics, kEtaTotalColumn_, kDrawn_), 1.0f);
  EXPECT_EQ(StatisticOf(statistics, kEtaHighColumn_, kDrawn_), 1.0f);
  EXPECT_EQ(StatisticOf(statistics, kEtaLowColumn_, kDrawn_), 0.0f);
  EXPECT_GT(StatisticOf(statistics, kEtaMaxColumn_, kDrawn_), kSplitVoteEta_);
  EXPECT_GT(StatisticOf(statistics, kEtaMaxColumn_ + 1, kDrawn_), kSplitVoteEta_);
  ExpectOnlyTheDrawnGaussianScored(statistics);
}

TEST_F(SplatStructureScorerWithVulkanTest, EveryRunAddsItsVotesToTheStatistics) {
  const std::vector<float> once = Score(TargetPlanes({true, true, true}), 0, 1);
  const std::vector<float> twice = Score(TargetPlanes({true, true, true}), 0, 2);
  EXPECT_EQ(StatisticOf(twice, kEtaTotalColumn_, kDrawn_), 2.0f);
  EXPECT_EQ(StatisticOf(twice, kEtaHighColumn_, kDrawn_), 2.0f);
  EXPECT_EQ(StatisticOf(twice, kEtaLowColumn_, kDrawn_), 0.0f);
  for (std::size_t axis = 0; axis < kAxisCount_; ++axis) {
    EXPECT_EQ(StatisticOf(twice, kEtaMaxColumn_ + axis, kDrawn_),
              StatisticOf(once, kEtaMaxColumn_ + axis, kDrawn_))
        << axis;
  }
  ExpectOnlyTheDrawnGaussianScored(twice);
}

TEST_F(SplatStructureScorerWithVulkanTest, ReadsTheTargetFromTheGivenFirstPlane) {
  const std::vector<float> flat_after_stripes =
      Score(TargetPlanes({true, true, true, false, false, false}), 3, 1);
  EXPECT_EQ(StatisticOf(flat_after_stripes, kEtaHighColumn_, kDrawn_), 0.0f);
  EXPECT_EQ(StatisticOf(flat_after_stripes, kEtaLowColumn_, kDrawn_), 1.0f);

  const std::vector<float> stripes_after_flat =
      Score(TargetPlanes({false, false, false, true, true, true}), 3, 1);
  EXPECT_EQ(StatisticOf(stripes_after_flat, kEtaHighColumn_, kDrawn_), 1.0f);
  EXPECT_EQ(StatisticOf(stripes_after_flat, kEtaLowColumn_, kDrawn_), 0.0f);
}

TEST_F(SplatStructureScorerWithVulkanTest, AGaussianBelowTheViewGradientThresholdIsNotScored) {
  static constexpr float kHighViewGradient = 1000.0f;
  settings_.set_structure_view_gradient(kHighViewGradient);
  const std::vector<float> statistics = Score(TargetPlanes({true, true, true}), 0, 1);
  ExpectUnscored(statistics, kDrawn_);
  ExpectOnlyTheDrawnGaussianScored(statistics);
}

TEST_F(SplatStructureScorerWithVulkanTest, RefusesAnEmptyTargetOrMissingStatistics) {
  const vulkan::VulkanBuffer target = BufferOf(TargetPlanes({false, false, false}));
  SplatStructureScorerWithVulkan scorer(*device_);
  EXPECT_THROW(
      scorer.Run(target, 0, 0, kCols_, resident_, mean_pixels_, sorted_slots_, camera_, settings_),
      std::invalid_argument);
  EXPECT_THROW(
      scorer.Run(target, 0, kRows_, 0, resident_, mean_pixels_, sorted_slots_, camera_, settings_),
      std::invalid_argument);
  VulkanResidentGaussians without_statistics = resident_;
  without_statistics.set_densify(nullptr);
  EXPECT_THROW(scorer.Run(target, 0, kRows_, kCols_, without_statistics, mean_pixels_,
                          sorted_slots_, camera_, settings_),
               std::invalid_argument);
  VulkanResidentGaussians without_parameters = resident_;
  without_parameters.set_parameters(nullptr);
  EXPECT_THROW(scorer.Run(target, 0, kRows_, kCols_, without_parameters, mean_pixels_,
                          sorted_slots_, camera_, settings_),
               std::invalid_argument);
  VulkanResidentGaussians empty = resident_;
  empty.set_count(0);
  EXPECT_THROW(
      scorer.Run(target, 0, kRows_, kCols_, empty, mean_pixels_, sorted_slots_, camera_, settings_),
      std::invalid_argument);
}

}  // namespace phase::infrastructure::splat
