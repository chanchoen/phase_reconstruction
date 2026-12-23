#ifndef TEST_UNIT_TEST_SUPPORT_SPLAT_SCENE_FIXTURE_H_
#define TEST_UNIT_TEST_SUPPORT_SPLAT_SCENE_FIXTURE_H_

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/transform/opacity_logit_converter.h"
#include "domain/splat/gaussian_set.h"
#include "test_support/random_gaussian_set_generator.h"
#include "test_support/sh_dc_color_converter.h"
#include "test_support/uniform_sampler.h"

namespace phase::test_support {

class SplatSceneFixture {
 public:
  static constexpr int kMinGaussianCount_ = 16;
  static constexpr float kHalfExtent_ = 3.0f;
  static constexpr float kSphereHeight_ = 0.6f;
  static constexpr float kSphereRadius_ = 0.4f;
  static constexpr double kGroundShare_ = 0.7;
  static constexpr int kShDegree_ = 1;

  static domain::splat::GaussianSet Run(std::uint32_t seed, int gaussian_count) {
    if (gaussian_count < kMinGaussianCount_) {
      throw std::invalid_argument("The splat scene fixture needs at least 16 Gaussians.");
    }
    UniformSampler sampler(seed);
    const int ground_count = static_cast<int>(kGroundShare_ * gaussian_count);
    const int sphere_count = gaussian_count - ground_count;
    domain::splat::GaussianSet gaussians =
        RandomGaussianSetGenerator::Allocate(gaussian_count, kShDegree_);
    const int grid =
        std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<double>(ground_count)))));
    const float spacing = 2.0f * kHalfExtent_ / static_cast<float>(grid);
    for (int index = 0; index < ground_count; ++index) {
      const int row = index / grid;
      const int column = index % grid;
      const float x = -kHalfExtent_ +
                      (static_cast<float>(column) + 0.5f + sampler.Sample(-0.3f, 0.3f)) * spacing;
      const float y =
          -kHalfExtent_ + (static_cast<float>(row) + 0.5f + sampler.Sample(-0.3f, 0.3f)) * spacing;
      const bool is_light =
          ((static_cast<int>(std::floor(x)) + static_cast<int>(std::floor(y))) & 1) == 0;
      const Eigen::Vector3f base =
          is_light ? Eigen::Vector3f(0.55f, 0.70f, 0.35f) : Eigen::Vector3f(0.30f, 0.45f, 0.20f);
      const Eigen::Vector3f color =
          base + Eigen::Vector3f(0.15f * x / kHalfExtent_, 0.0f, 0.15f * y / kHalfExtent_) +
          Eigen::Vector3f::Constant(sampler.Sample(-0.03f, 0.03f));
      Set(&gaussians, index, Eigen::Vector3f(x, y, 0.0f),
          Eigen::Vector3f(0.7f * spacing, 0.7f * spacing, 0.1f * spacing),
          Eigen::Quaternionf::Identity(), 0.95f, color);
    }
    const float patch = std::sqrt(4.0f * kPi_ * kSphereRadius_ * kSphereRadius_ /
                                  static_cast<float>(std::max(sphere_count, 1)));
    const Eigen::Vector3f center(0.0f, 0.0f, kSphereHeight_);
    for (int index = 0; index < sphere_count; ++index) {
      const Eigen::Vector3f normal = FibonacciDirection(index, sphere_count);
      const Eigen::Vector3f color(0.5f + 0.4f * normal.x(), 0.5f + 0.4f * normal.y(),
                                  0.5f + 0.4f * normal.z());
      Set(&gaussians, ground_count + index, center + kSphereRadius_ * normal,
          Eigen::Vector3f(0.8f * patch, 0.8f * patch, 0.12f * patch),
          Eigen::Quaternionf::FromTwoVectors(Eigen::Vector3f::UnitZ(), normal), 0.96f, color);
    }
    return gaussians;
  }

 private:
  static void Set(domain::splat::GaussianSet* gaussians, Eigen::Index row,
                  const Eigen::Vector3f& position, const Eigen::Vector3f& scale,
                  const Eigen::Quaternionf& rotation, float opacity, const Eigen::Vector3f& color) {
    gaussians->positions().row(row) = position.transpose();
    gaussians->log_scales().row(row) = scale.array().log().matrix().transpose();
    const Eigen::Quaternionf unit = rotation.normalized();
    gaussians->rotations().row(row) = Eigen::RowVector4f(unit.w(), unit.x(), unit.y(), unit.z());
    gaussians->logit_opacities()(row) = core::geometry::OpacityLogitConverter::ToLogit(opacity);
    const Eigen::Vector3f clamped = color.cwiseMax(0.0f).cwiseMin(1.0f);
    Eigen::MatrixXf& sh_coefficients = gaussians->sh_coefficients();
    for (int channel = 0; channel < 3; ++channel) {
      sh_coefficients(row, channel) = ShDcColorConverter::ToCoefficient(clamped(channel));
      sh_coefficients(row, 6 + channel) = 0.05f;
    }
  }

  static Eigen::Vector3f FibonacciDirection(int index, int count) {
    const float golden_angle = kPi_ * (3.0f - std::sqrt(5.0f));
    const float z = 1.0f - 2.0f * (static_cast<float>(index) + 0.5f) / static_cast<float>(count);
    const float radius = std::sqrt(std::max(0.0f, 1.0f - z * z));
    const float angle = golden_angle * static_cast<float>(index);
    return Eigen::Vector3f(radius * std::cos(angle), radius * std::sin(angle), z);
  }

  static constexpr float kPi_ = 3.14159265358979f;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_SPLAT_SCENE_FIXTURE_H_
