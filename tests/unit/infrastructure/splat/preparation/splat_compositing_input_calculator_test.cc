#include "infrastructure/splat/preparation/splat_compositing_input_calculator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/rasterization_input_validator_with_exception.h"
#include "infrastructure/splat/splat_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/cpu_reference/splat_projection_calculator_with_ewa.h"

namespace phase::infrastructure::splat {

using domain::splat::ProjectedSplat;
using domain::splat::RenderSettings;

TEST(SplatCompositingInputCalculator, MatchesReferenceProjectionAndOrder) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(64, 48, 60.0f);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 200, 3, 3u);
  const RenderSettings settings = test_support::MakeSettings(camera);
  const std::vector<ProjectedSplat> projected =
      core::geometry::SplatProjectionCalculatorWithEwa::Run(gaussians, camera, settings);
  std::vector<int> order;
  for (std::size_t index = 0; index < projected.size(); ++index) {
    if (projected[index].is_visible()) {
      order.push_back(static_cast<int>(index));
    }
  }
  std::sort(order.begin(), order.end(), [&projected](int left, int right) {
    const float left_depth = projected[static_cast<std::size_t>(left)].depth();
    const float right_depth = projected[static_cast<std::size_t>(right)].depth();
    return left_depth < right_depth || (left_depth == right_depth && left < right);
  });

  const SplatCompositingInput input =
      SplatCompositingInputCalculator::Run(gaussians, camera, settings);
  ASSERT_EQ(input.sorted_splats.size(), order.size());
  ASSERT_EQ(input.gaussian_indices.size(), order.size());
  ASSERT_EQ(input.opacity_compensations.size(), order.size());
  ASSERT_LT(order.size(), static_cast<std::size_t>(gaussians.size()));
  for (std::size_t slot = 0; slot < order.size(); ++slot) {
    const ProjectedSplat& expected = projected[static_cast<std::size_t>(order[slot])];
    const GpuSplat& actual = input.sorted_splats[slot];
    EXPECT_EQ(input.gaussian_indices[slot], order[slot]);
    EXPECT_EQ(input.opacity_compensations[slot], expected.opacity_compensation());
    EXPECT_EQ(actual.mean_x, expected.mean_pixel().x());
    EXPECT_EQ(actual.mean_y, expected.mean_pixel().y());
    EXPECT_EQ(actual.conic_a, expected.conic().x());
    EXPECT_EQ(actual.conic_b, expected.conic().y());
    EXPECT_EQ(actual.conic_c, expected.conic().z());
    EXPECT_EQ(actual.opacity, expected.opacity());
    EXPECT_EQ(actual.color_red, expected.color().x());
    EXPECT_EQ(actual.color_green, expected.color().y());
    EXPECT_EQ(actual.color_blue, expected.color().z());
    EXPECT_EQ(actual.pixel_min_x, expected.extent().pixel_min().x());
    EXPECT_EQ(actual.pixel_min_y, expected.extent().pixel_min().y());
    EXPECT_EQ(actual.pixel_max_x, expected.extent().pixel_max().x());
    EXPECT_EQ(actual.pixel_max_y, expected.extent().pixel_max().y());
    EXPECT_EQ(actual.tile_min_x, expected.extent().tile_min().x());
    EXPECT_EQ(actual.tile_max_y, expected.extent().tile_max().y());
  }
}

TEST(SplatCompositingInputCalculator, EqualDepthsAreOrderedByGaussianIndex) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(32, 24, 30.0f);
  const RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 4.0f), 0.3f, 0.5f,
                               Eigen::Vector3f(0.1f, 0.0f, 0.0f));
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.1f, 0.0f, 2.0f), 0.3f, 0.5f,
                               Eigen::Vector3f(0.2f, 0.0f, 0.0f));
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(-0.1f, 0.0f, 2.0f), 0.3f, 0.5f,
                               Eigen::Vector3f(0.3f, 0.0f, 0.0f));
  const SplatCompositingInput input =
      SplatCompositingInputCalculator::Run(gaussians, camera, settings);
  ASSERT_EQ(input.sorted_splats.size(), 3u);
  EXPECT_NEAR(input.sorted_splats[0].color_red, 0.2f, 1e-6f);
  EXPECT_NEAR(input.sorted_splats[1].color_red, 0.3f, 1e-6f);
  EXPECT_NEAR(input.sorted_splats[2].color_red, 0.1f, 1e-6f);
}

TEST(SplatCompositingInputCalculator, RejectsImageSizeMismatch) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(32, 24, 30.0f);
  RenderSettings settings = test_support::MakeSettings(camera);
  settings.set_image_height(25);
  EXPECT_THROW(
      SplatCompositingInputCalculator::Run(test_support::MakeEmptySet(0), camera, settings),
      std::invalid_argument);
}

static std::string ReferenceRejection(const domain::splat::GaussianSet& gaussians,
                                      const domain::frame::PinholeCamera& camera,
                                      const RenderSettings& settings) {
  if (core::geometry::SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings) !=
      nullptr) {
    return "";
  }
  try {
    RasterizationInputValidatorWithException::Run(gaussians, camera, settings);
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return "rejected without a failing input rule";
}

static std::string InputRejection(const domain::splat::GaussianSet& gaussians,
                                  const domain::frame::PinholeCamera& camera,
                                  const RenderSettings& settings) {
  try {
    SplatCompositingInputCalculator::Run(gaussians, camera, settings);
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return "";
}

TEST(SplatCompositingInputCalculator, RejectsInvalidInputsLikeTheReference) {
  const domain::frame::PinholeCamera valid_camera = test_support::MakeCamera(32, 24, 30.0f);
  const RenderSettings valid_settings = test_support::MakeSettings(valid_camera);
  const domain::splat::GaussianSet valid_gaussians = test_support::MakeEmptySet(1);

  domain::splat::GaussianSet bad_gaussians = valid_gaussians;
  bad_gaussians.sh_coefficients().resize(0, 5);
  domain::frame::PinholeCamera bad_camera = valid_camera;
  bad_camera.set_fx(0.0f);
  RenderSettings bad_size = valid_settings;
  bad_size.set_image_height(25);
  RenderSettings bad_alpha = valid_settings;
  bad_alpha.set_max_alpha(1.5f);
  RenderSettings bad_background = valid_settings;
  bad_background.background_rgb().x() = std::numeric_limits<float>::quiet_NaN();

  struct Case {
    const domain::splat::GaussianSet* gaussians;
    const domain::frame::PinholeCamera* camera;
    const RenderSettings* settings;
    const char* expected;
  };
  const Case cases[] = {
      {&bad_gaussians, &valid_camera, &valid_settings,
       "Gaussian set has inconsistent field shapes."},
      {&valid_gaussians, &bad_camera, &valid_settings, "Camera intrinsics are invalid."},
      {&valid_gaussians, &valid_camera, &bad_size,
       "Render image size must match the camera image size."},
      {&valid_gaussians, &valid_camera, &bad_alpha, "Render settings are out of range."},
      {&valid_gaussians, &valid_camera, &bad_background, "Render settings are out of range."},
  };
  for (const auto& invalid : cases) {
    EXPECT_EQ(ReferenceRejection(*invalid.gaussians, *invalid.camera, *invalid.settings),
              invalid.expected);
    EXPECT_EQ(InputRejection(*invalid.gaussians, *invalid.camera, *invalid.settings),
              invalid.expected);
  }
  EXPECT_EQ(InputRejection(valid_gaussians, valid_camera, valid_settings), "");
}

}  // namespace phase::infrastructure::splat
