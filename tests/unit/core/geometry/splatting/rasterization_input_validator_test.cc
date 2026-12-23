#include "core/geometry/splatting/rasterization_input_validator.h"

#include <gtest/gtest.h>

#include <limits>
#include <optional>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

static std::optional<RasterizationInputFailure> Failure(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  return RasterizationInputValidator::Run(gaussians, camera, settings);
}

class RasterizationInputValidatorTest : public ::testing::Test {
 protected:
  domain::frame::PinholeCamera camera_ = test_support::MakeCamera(24, 18, 26.0f);
  domain::splat::RenderSettings settings_ = test_support::MakeSettings(camera_);
  domain::splat::GaussianSet gaussians_ = test_support::MakeEmptySet(1);
};

TEST_F(RasterizationInputValidatorTest, AcceptsValidInputs) {
  EXPECT_FALSE(Failure(gaussians_, camera_, settings_).has_value());
  settings_.set_min_alpha(0.0f);
  settings_.set_max_alpha(1.0f);
  settings_.set_transmittance_epsilon(0.0f);
  EXPECT_FALSE(Failure(gaussians_, camera_, settings_).has_value());
}

TEST_F(RasterizationInputValidatorTest, RejectsInconsistentGaussianSet) {
  gaussians_.sh_coefficients().resize(0, 5);
  EXPECT_EQ(Failure(gaussians_, camera_, settings_),
            RasterizationInputFailure::kInconsistentGaussians);
}

TEST_F(RasterizationInputValidatorTest, RejectsInvalidCamera) {
  camera_.set_fx(0.0f);
  EXPECT_EQ(Failure(gaussians_, camera_, settings_), RasterizationInputFailure::kInvalidCamera);
}

TEST_F(RasterizationInputValidatorTest, RejectsImageSizeMismatch) {
  settings_.set_image_width(23);
  EXPECT_EQ(Failure(gaussians_, camera_, settings_), RasterizationInputFailure::kImageSizeMismatch);
  settings_.set_image_width(24);
  settings_.set_image_height(19);
  EXPECT_EQ(Failure(gaussians_, camera_, settings_), RasterizationInputFailure::kImageSizeMismatch);
}

TEST_F(RasterizationInputValidatorTest, RejectsOutOfRangeSettings) {
  const float not_a_number = std::numeric_limits<float>::quiet_NaN();
  const RasterizationInputFailure expected = RasterizationInputFailure::kSettingsOutOfRange;
  domain::splat::RenderSettings settings = settings_;
  settings.set_min_alpha(-0.1f);
  EXPECT_EQ(Failure(gaussians_, camera_, settings), expected);
  settings = settings_;
  settings.set_min_alpha(not_a_number);
  EXPECT_EQ(Failure(gaussians_, camera_, settings), expected);
  settings = settings_;
  settings.set_max_alpha(0.0f);
  EXPECT_EQ(Failure(gaussians_, camera_, settings), expected);
  settings = settings_;
  settings.set_max_alpha(1.5f);
  EXPECT_EQ(Failure(gaussians_, camera_, settings), expected);
  settings = settings_;
  settings.set_transmittance_epsilon(-1e-4f);
  EXPECT_EQ(Failure(gaussians_, camera_, settings), expected);
  settings = settings_;
  settings.background_rgb().y() = std::numeric_limits<float>::infinity();
  EXPECT_EQ(Failure(gaussians_, camera_, settings), expected);
}

TEST_F(RasterizationInputValidatorTest, ReportsTheFirstFailingRule) {
  gaussians_.sh_coefficients().resize(0, 5);
  camera_.set_fy(-1.0f);
  settings_.set_max_alpha(2.0f);
  EXPECT_EQ(Failure(gaussians_, camera_, settings_),
            RasterizationInputFailure::kInconsistentGaussians);
}

}  // namespace phase::core::geometry
