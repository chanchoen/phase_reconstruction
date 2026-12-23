#ifndef TEST_UNIT_TEST_SUPPORT_RANDOM_GAUSSIAN_SET_GENERATOR_H_
#define TEST_UNIT_TEST_SUPPORT_RANDOM_GAUSSIAN_SET_GENERATOR_H_

#include <cmath>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/transform/opacity_logit_converter.h"
#include "domain/splat/gaussian_set.h"
#include "test_support/sh_dc_color_converter.h"
#include "test_support/uniform_sampler.h"

namespace phase::test_support {

class RandomGaussianSetGenerator {
 public:
  static domain::splat::GaussianSet Run(int count, const Eigen::Vector3f& half_extent,
                                        UniformSampler* sampler) {
    domain::splat::GaussianSet gaussians = Allocate(count, kShDegree_);
    Eigen::MatrixXf& positions = gaussians.positions();
    Eigen::MatrixXf& log_scales = gaussians.log_scales();
    Eigen::MatrixXf& rotations = gaussians.rotations();
    Eigen::VectorXf& logit_opacities = gaussians.logit_opacities();
    Eigen::MatrixXf& sh_coefficients = gaussians.sh_coefficients();
    for (Eigen::Index row = 0; row < count; ++row) {
      for (int axis = 0; axis < 3; ++axis) {
        positions(row, axis) = sampler->Sample(-half_extent(axis), half_extent(axis));
      }
      for (int axis = 0; axis < 3; ++axis) {
        log_scales(row, axis) = std::log(sampler->Sample(kMinScale_, kMaxScale_));
      }
      rotations.row(row) = SampleRotation(sampler).transpose();
      logit_opacities(row) = core::geometry::OpacityLogitConverter::ToLogit(
          sampler->Sample(kMinOpacity_, kMaxOpacity_));
      for (int channel = 0; channel < 3; ++channel) {
        sh_coefficients(row, channel) =
            ShDcColorConverter::ToCoefficient(sampler->Sample(kMinColor_, kMaxColor_));
      }
      for (Eigen::Index column = 3; column < sh_coefficients.cols(); ++column) {
        sh_coefficients(row, column) = sampler->Sample(-kHigherBandExtent_, kHigherBandExtent_);
      }
    }
    return gaussians;
  }

  static domain::splat::GaussianSet Allocate(Eigen::Index count, int sh_degree) {
    domain::splat::GaussianSet gaussians;
    gaussians.set_sh_degree(sh_degree);
    gaussians.positions() = Eigen::MatrixXf::Zero(count, 3);
    gaussians.log_scales() = Eigen::MatrixXf::Zero(count, 3);
    gaussians.rotations() = Eigen::MatrixXf::Zero(count, 4);
    gaussians.logit_opacities() = Eigen::VectorXf::Zero(count);
    gaussians.sh_coefficients() =
        Eigen::MatrixXf::Zero(count, domain::splat::GaussianSet::ShColumnCount(sh_degree));
    return gaussians;
  }

 private:
  static Eigen::Vector4f SampleRotation(UniformSampler* sampler) {
    Eigen::Vector4f quaternion;
    for (int component = 0; component < 4; ++component) {
      quaternion(component) = sampler->Sample(-1.0f, 1.0f);
    }
    if (quaternion.norm() < kMinQuaternionNorm_) {
      quaternion = Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f);
    }
    return quaternion.normalized();
  }

  static constexpr int kShDegree_ = 1;
  static constexpr float kMinScale_ = 0.06f;
  static constexpr float kMaxScale_ = 0.16f;
  static constexpr float kMinOpacity_ = 0.6f;
  static constexpr float kMaxOpacity_ = 0.95f;
  static constexpr float kMinColor_ = 0.05f;
  static constexpr float kMaxColor_ = 0.95f;
  static constexpr float kHigherBandExtent_ = 0.1f;
  static constexpr float kMinQuaternionNorm_ = 1e-3f;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_RANDOM_GAUSSIAN_SET_GENERATOR_H_
