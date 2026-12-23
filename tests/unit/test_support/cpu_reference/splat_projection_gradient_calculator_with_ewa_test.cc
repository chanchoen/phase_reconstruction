#include "test_support/cpu_reference/splat_projection_gradient_calculator_with_ewa.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "test_support/cpu_reference/splat_projection_calculator_with_ewa.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

static double ScreenFunctional(const domain::splat::ProjectedSplat& splat,
                               const SplatScreenGradient& weights) {
  return static_cast<double>(weights.mean_pixel.dot(splat.mean_pixel())) +
         static_cast<double>(weights.conic.dot(splat.conic())) +
         static_cast<double>(weights.opacity) * splat.opacity() +
         static_cast<double>(weights.color.dot(splat.color()));
}

static double NumericDerivative(const domain::splat::GaussianSet& gaussians, Eigen::Index index,
                                float* value, const domain::frame::PinholeCamera& camera,
                                const domain::splat::RenderSettings& settings,
                                const SplatScreenGradient& weights) {
  constexpr float kStep = 1e-3f;
  const float original = *value;
  *value = original + kStep;
  const float plus_value = *value;
  const double plus =
      ScreenFunctional(SplatProjectionCalculatorWithEwa::Run(
                           gaussians, camera, settings)[static_cast<std::size_t>(index)],
                       weights);
  *value = original - kStep;
  const float minus_value = *value;
  const double minus =
      ScreenFunctional(SplatProjectionCalculatorWithEwa::Run(
                           gaussians, camera, settings)[static_cast<std::size_t>(index)],
                       weights);
  *value = original;
  return (plus - minus) / (static_cast<double>(plus_value) - minus_value);
}

static void ExpectClose(double analytic, double numeric, const char* name, Eigen::Index index,
                        int component) {
  EXPECT_NEAR(analytic, numeric, 1e-2 * std::max(std::abs(analytic), std::abs(numeric)) + 1e-3)
      << name << "[" << index << "][" << component << "]";
}

TEST(SplatProjectionGradientCalculatorWithEwaTest, MatchesFiniteDifferencesOfScreenQuantities) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 6, 3, 77u);
  test_support::AppendOffFrustumGaussian(&gaussians, camera);
  const std::vector<domain::splat::ProjectedSplat> projected =
      SplatProjectionCalculatorWithEwa::Run(gaussians, camera, settings);

  test_support::UniformSampler sampler(78u);
  for (Eigen::Index index = 0; index < gaussians.size(); ++index) {
    const domain::splat::ProjectedSplat& splat = projected[static_cast<std::size_t>(index)];
    ASSERT_TRUE(splat.is_visible());
    SplatScreenGradient weights;
    for (int axis = 0; axis < 2; ++axis) {
      weights.mean_pixel(axis) = sampler.Sample(-1.0f, 1.0f);
    }
    for (int component = 0; component < 3; ++component) {
      weights.conic(component) = 10.0f * sampler.Sample(-1.0f, 1.0f);
    }
    weights.opacity = sampler.Sample(-1.0f, 1.0f);
    for (int channel = 0; channel < 3; ++channel) {
      weights.color(channel) = sampler.Sample(-1.0f, 1.0f);
    }
    const SplatParameterGradient analytic = *SplatProjectionGradientCalculatorWithEwa::Run(
        gaussians, index, camera, settings, splat, weights);

    domain::splat::GaussianSet perturbed = gaussians;
    for (int axis = 0; axis < 3; ++axis) {
      ExpectClose(analytic.position(axis),
                  NumericDerivative(perturbed, index, &perturbed.positions()(index, axis), camera,
                                    settings, weights),
                  "position", index, axis);
      ExpectClose(analytic.log_scale(axis),
                  NumericDerivative(perturbed, index, &perturbed.log_scales()(index, axis), camera,
                                    settings, weights),
                  "log_scale", index, axis);
    }
    for (int component = 0; component < 4; ++component) {
      ExpectClose(analytic.rotation(component),
                  NumericDerivative(perturbed, index, &perturbed.rotations()(index, component),
                                    camera, settings, weights),
                  "rotation", index, component);
    }
    ExpectClose(analytic.logit_opacity,
                NumericDerivative(perturbed, index, &perturbed.logit_opacities()(index), camera,
                                  settings, weights),
                "logit_opacity", index, 0);
    for (int column = 0; column < static_cast<int>(gaussians.sh_coefficients().cols()); ++column) {
      ExpectClose(analytic.sh_coefficients(column),
                  NumericDerivative(perturbed, index, &perturbed.sh_coefficients()(index, column),
                                    camera, settings, weights),
                  "sh_coefficient", index, column);
    }
  }
}

TEST(SplatProjectionGradientCalculatorWithEwa, InvisibleSplatGetsZeroGradient) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(2);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, -1.0f), 0.5f, 0.5f,
                               Eigen::Vector3f(0.5f, 0.5f, 0.5f));
  SplatScreenGradient weights;
  weights.mean_pixel = Eigen::Vector2f::Ones();
  weights.opacity = 1.0f;
  const SplatParameterGradient gradient = *SplatProjectionGradientCalculatorWithEwa::Run(
      gaussians, 0, camera, settings, domain::splat::ProjectedSplat{}, weights);
  EXPECT_TRUE(gradient.position.isZero(0.0f));
  EXPECT_EQ(gradient.logit_opacity, 0.0f);
  EXPECT_EQ(gradient.sh_coefficients.size(), gaussians.sh_coefficients().cols());
  EXPECT_TRUE(gradient.sh_coefficients.isZero(0.0f));
}

}  // namespace phase::core::geometry
