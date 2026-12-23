#include "test_support/cpu_reference/splat_projection_calculator_with_ewa.h"

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "core/geometry/splatting/spherical_harmonics_evaluator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

TEST(SplatProjectionCalculatorWithEwa, ActivatesOpacityAndEvaluatesColorPerGaussian) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 4, 3, 31u);
  const std::vector<domain::splat::ProjectedSplat> projected =
      SplatProjectionCalculatorWithEwa::Run(gaussians, camera, settings);
  ASSERT_EQ(projected.size(), 4u);
  const Eigen::Vector3f camera_center =
      -camera.rotation_camera_from_world().transpose() * camera.translation_camera_from_world();
  for (Eigen::Index index = 0; index < gaussians.size(); ++index) {
    const domain::splat::ProjectedSplat& splat = projected[static_cast<std::size_t>(index)];
    ASSERT_TRUE(splat.is_visible());
    const float activated = 1.0f / (1.0f + std::exp(-gaussians.logit_opacities()(index)));
    EXPECT_FLOAT_EQ(splat.opacity(), activated * splat.opacity_compensation());
    EXPECT_GT(splat.opacity_compensation(), 0.0f);
    EXPECT_LT(splat.opacity_compensation(), 1.0f);
    const Eigen::Vector3f mean = gaussians.positions().row(index).transpose();
    EXPECT_EQ(splat.color(), geometry::SphericalHarmonicsEvaluator::Run(
                                 gaussians.sh_coefficients().row(index), 3, mean - camera_center));
    const Eigen::Vector3f point_camera =
        camera.rotation_camera_from_world() * mean + camera.translation_camera_from_world();
    EXPECT_FLOAT_EQ(splat.depth(), point_camera.z());
    EXPECT_TRUE(splat.extent().is_visible());
  }
}

TEST(SplatProjectionCalculatorWithEwa, CullsGaussiansBehindCameraOrOffImage) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.2f, 0.5f,
                               Eigen::Vector3f(0.5f, 0.5f, 0.5f));
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, -3.0f), 0.2f, 0.5f,
                               Eigen::Vector3f(0.5f, 0.5f, 0.5f));
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(6.0f, 0.0f, 3.0f), 0.05f, 0.5f,
                               Eigen::Vector3f(0.5f, 0.5f, 0.5f));
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.2f, 0.5f,
                               Eigen::Vector3f(0.5f, 0.5f, 0.5f));
  gaussians.logit_opacities()(3) = std::nanf("");
  const std::vector<domain::splat::ProjectedSplat> projected =
      SplatProjectionCalculatorWithEwa::Run(gaussians, camera, settings);
  EXPECT_TRUE(projected[0].is_visible());
  EXPECT_FALSE(projected[1].is_visible());
  EXPECT_FALSE(projected[2].is_visible());
  EXPECT_FALSE(projected[3].is_visible());
}

}  // namespace phase::core::geometry
