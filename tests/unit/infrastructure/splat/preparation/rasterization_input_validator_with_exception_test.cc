#include "infrastructure/splat/preparation/rasterization_input_validator_with_exception.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "infrastructure/splat/splat_test_support.h"

namespace phase::infrastructure::splat {

static std::string MessageOf(const domain::splat::GaussianSet& gaussians,
                             const domain::frame::PinholeCamera& camera,
                             const domain::splat::RenderSettings& settings) {
  try {
    RasterizationInputValidatorWithException::Run(gaussians, camera, settings);
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return std::string();
}

TEST(RasterizationInputValidatorWithException, AcceptsValidInputsWithoutThrowing) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  EXPECT_NO_THROW(RasterizationInputValidatorWithException::Run(
      test_support::MakeEmptySet(1), camera, test_support::MakeSettings(camera)));
}

TEST(RasterizationInputValidatorWithException, ThrowsInvalidArgumentNamingTheFailedRule) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet inconsistent = test_support::MakeEmptySet(1);
  inconsistent.sh_coefficients().resize(0, 5);
  EXPECT_EQ(MessageOf(inconsistent, camera, settings),
            "Gaussian set has inconsistent field shapes.");
  domain::frame::PinholeCamera flat = camera;
  flat.set_fx(0.0f);
  EXPECT_EQ(MessageOf(test_support::MakeEmptySet(1), flat, settings),
            "Camera intrinsics are invalid.");
  domain::splat::RenderSettings narrow = settings;
  narrow.set_image_width(23);
  EXPECT_EQ(MessageOf(test_support::MakeEmptySet(1), camera, narrow),
            "Render image size must match the camera image size.");
  domain::splat::RenderSettings opaque = settings;
  opaque.set_max_alpha(1.5f);
  EXPECT_EQ(MessageOf(test_support::MakeEmptySet(1), camera, opaque),
            "Render settings are out of range.");
}

}  // namespace phase::infrastructure::splat
