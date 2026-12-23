#ifndef TEST_UNIT_INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_TEST_SUPPORT_H_

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat::test_support {

class SplatRasterTestFixture : public ::testing::Test {
 protected:
  using LabelImage = Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>;

  static constexpr float kImageTolerance_ = 1e-4f;
  static constexpr float kGradientRelativeTolerance_ = 2e-5f;
  static constexpr std::size_t kWeightBytes_ = std::size_t{256} << 20;

  void SetUp() override {
    device_ = vulkan::test_support::SharedVulkanRenderDevice();
    if (device_ == nullptr) {
      GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
    }
    camera_ = MakeTiltedCamera(64, 48, 0.9f * 64.0f);
    gaussians_ = GenerateOverlappingScene(camera_, 150, 3, 71u);
    settings_ = MakeSettings(camera_);
  }

  void TearDown() override {
    if (device_ != nullptr) {
      EXPECT_EQ(device_->validation_error_count(), 0)
          << vulkan::test_support::ValidationReport(*device_);
    }
  }

  std::unique_ptr<SplatPreparationPassWithVulkan> Prepare(
      std::size_t entry_capacity = PreparationTestValues::kEntryCapacity_) const {
    std::unique_ptr<SplatPreparationPassWithVulkan> prepared =
        std::make_unique<SplatPreparationPassWithVulkan>(*device_, entry_capacity);
    prepared->set_tile_culling(true);
    prepared->UploadGaussians(gaussians_);
    prepared->Run(camera_, settings_);
    return prepared;
  }

  LabelImage MakeLabels() const {
    LabelImage labels(camera_.height(), camera_.width());
    for (int y = 0; y < camera_.height(); ++y) {
      for (int x = 0; x < camera_.width(); ++x) {
        labels(y, x) = x < 20 ? 0u : (x < 40 ? 3u : (y < 24 ? 7u : 100u));
      }
    }
    return labels;
  }

  static float RelativeDifference(const Eigen::MatrixXf& reference, const Eigen::MatrixXf& actual,
                                  float scale_floor = 0.0f) {
    if (reference.rows() != actual.rows() || reference.cols() != actual.cols() ||
        !actual.allFinite()) {
      return std::numeric_limits<float>::infinity();
    }
    if (reference.size() == 0) {
      return 0.0f;
    }
    const float difference = (reference - actual).cwiseAbs().maxCoeff();
    if (difference == 0.0f) {
      return 0.0f;
    }
    const float scale = std::max(reference.cwiseAbs().maxCoeff(), scale_floor);
    return scale > 0.0f ? difference / scale : std::numeric_limits<float>::infinity();
  }

  static void ExpectGradientsMatch(const domain::splat::GaussianSetGradients& reference,
                                   const domain::splat::GaussianSetGradients& actual) {
    const float log_scale_scale = reference.log_scales().cwiseAbs().maxCoeff();
    EXPECT_LE(RelativeDifference(reference.positions(), actual.positions()),
              kGradientRelativeTolerance_);
    EXPECT_LE(RelativeDifference(reference.log_scales(), actual.log_scales()),
              kGradientRelativeTolerance_);
    EXPECT_LE(RelativeDifference(reference.rotations(), actual.rotations(), log_scale_scale),
              kGradientRelativeTolerance_);
    EXPECT_LE(RelativeDifference(reference.logit_opacities(), actual.logit_opacities()),
              kGradientRelativeTolerance_);
    EXPECT_LE(RelativeDifference(reference.sh_coefficients(), actual.sh_coefficients()),
              kGradientRelativeTolerance_);
    EXPECT_LE(RelativeDifference(reference.mean_pixels(), actual.mean_pixels()),
              kGradientRelativeTolerance_);
    EXPECT_LE(RelativeDifference(reference.camera_pose(), actual.camera_pose()),
              kGradientRelativeTolerance_);
  }

  static bool IsSameMatrix(const Eigen::MatrixXf& left, const Eigen::MatrixXf& right) {
    return left.rows() == right.rows() && left.cols() == right.cols() && left == right;
  }

  static bool AreSameGradients(const domain::splat::GaussianSetGradients& left,
                               const domain::splat::GaussianSetGradients& right) {
    return IsSameMatrix(left.positions(), right.positions()) &&
           IsSameMatrix(left.log_scales(), right.log_scales()) &&
           IsSameMatrix(left.rotations(), right.rotations()) &&
           IsSameMatrix(left.logit_opacities(), right.logit_opacities()) &&
           IsSameMatrix(left.sh_coefficients(), right.sh_coefficients()) &&
           IsSameMatrix(left.mean_pixels(), right.mean_pixels()) &&
           left.camera_pose() == right.camera_pose();
  }

  vulkan::VulkanDevice* device_ = nullptr;
  domain::frame::PinholeCamera camera_;
  domain::splat::GaussianSet gaussians_;
  domain::splat::RenderSettings settings_;
};

}  // namespace phase::infrastructure::splat::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_TEST_SUPPORT_H_
