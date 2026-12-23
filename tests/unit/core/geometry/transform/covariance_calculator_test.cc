#include "core/geometry/transform/covariance_calculator.h"

#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <random>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/transform/rotation_matrix_calculator.h"

namespace phase::core::geometry {

static Eigen::Vector4f RandomQuaternion(std::mt19937& generator) {
  std::normal_distribution<float> distribution(0.0f, 1.0f);
  return Eigen::Vector4f(distribution(generator), distribution(generator), distribution(generator),
                         distribution(generator));
}

static Eigen::Vector3f RandomLogScale(std::mt19937& generator) {
  std::uniform_real_distribution<float> distribution(-4.0f, 1.0f);
  return Eigen::Vector3f(distribution(generator), distribution(generator), distribution(generator));
}

TEST(CovarianceCalculator, IsotropicScaleIsRotationInvariant) {
  constexpr float kRelativeTolerance = 1e-5f;
  std::mt19937 generator(23);
  const float log_scale = -1.2f;
  const Eigen::Matrix3f expected = std::exp(2.0f * log_scale) * Eigen::Matrix3f::Identity();
  for (int sample = 0; sample < 32; ++sample) {
    const Eigen::Matrix3f covariance = CovarianceCalculator::Run(
        Eigen::Vector3f::Constant(log_scale), RandomQuaternion(generator));
    EXPECT_TRUE(covariance.isApprox(expected, kRelativeTolerance));
  }
}

TEST(CovarianceCalculator, IdentityRotationGivesDiagonalOfSquaredScales) {
  constexpr float kRelativeTolerance = 1e-5f;
  const Eigen::Vector3f log_scale(-1.0f, 0.0f, 0.5f);
  const Eigen::Matrix3f covariance =
      CovarianceCalculator::Run(log_scale, Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f));
  const Eigen::Vector3f squared_scales = (2.0f * log_scale).array().exp();
  EXPECT_TRUE(
      covariance.isApprox(Eigen::Matrix3f(squared_scales.asDiagonal()), kRelativeTolerance));
}

TEST(CovarianceCalculator, EigenvaluesAreSquaredScales) {
  std::mt19937 generator(29);
  for (int sample = 0; sample < 32; ++sample) {
    const Eigen::Vector3f log_scale = RandomLogScale(generator);
    const Eigen::Matrix3f covariance =
        CovarianceCalculator::Run(log_scale, RandomQuaternion(generator));
    const Eigen::SelfAdjointEigenSolver<Eigen::Matrix3f> solver(covariance);
    Eigen::Vector3f expected = (2.0f * log_scale).array().exp();
    std::sort(expected.data(), expected.data() + expected.size());
    for (int axis = 0; axis < 3; ++axis) {
      EXPECT_NEAR(solver.eigenvalues()(axis), expected(axis), 1e-4f * expected.maxCoeff() + 1e-7f);
    }
  }
}

TEST(CovarianceCalculator, RotationColumnsAreEigenvectors) {
  std::mt19937 generator(31);
  for (int sample = 0; sample < 32; ++sample) {
    const Eigen::Vector3f log_scale = RandomLogScale(generator);
    const Eigen::Vector4f quaternion = RandomQuaternion(generator);
    const Eigen::Matrix3f covariance = CovarianceCalculator::Run(log_scale, quaternion);
    const Eigen::Matrix3f rotation = RotationMatrixCalculator::Run(quaternion);
    const float largest_variance = std::exp(2.0f * log_scale.maxCoeff());
    for (int axis = 0; axis < 3; ++axis) {
      const Eigen::Vector3f direction = rotation.col(axis);
      const Eigen::Vector3f expected = std::exp(2.0f * log_scale(axis)) * direction;
      EXPECT_LT((covariance * direction - expected).norm(), 1e-5f * largest_variance);
    }
  }
}

TEST(CovarianceCalculator, ResultIsExactlySymmetricAndPositiveDefinite) {
  std::mt19937 generator(37);
  for (int sample = 0; sample < 64; ++sample) {
    const Eigen::Matrix3f covariance =
        CovarianceCalculator::Run(RandomLogScale(generator), RandomQuaternion(generator));
    EXPECT_EQ(covariance, covariance.transpose());
    const Eigen::LLT<Eigen::Matrix3f> cholesky(covariance);
    EXPECT_EQ(cholesky.info(), Eigen::Success);
  }
}

TEST(CovarianceCalculator, RotatingQuaternionConjugatesCovariance) {
  std::mt19937 generator(41);
  for (int sample = 0; sample < 32; ++sample) {
    const Eigen::Vector3f log_scale = RandomLogScale(generator);
    const Eigen::Vector4f base_wxyz = RandomQuaternion(generator).normalized();
    const Eigen::Vector4f extra_wxyz = RandomQuaternion(generator).normalized();
    const Eigen::Quaternionf base(base_wxyz(0), base_wxyz(1), base_wxyz(2), base_wxyz(3));
    const Eigen::Quaternionf extra(extra_wxyz(0), extra_wxyz(1), extra_wxyz(2), extra_wxyz(3));
    const Eigen::Quaternionf combined = extra * base;

    const Eigen::Matrix3f extra_rotation = extra.toRotationMatrix();
    const Eigen::Matrix3f expected = extra_rotation *
                                     CovarianceCalculator::Run(log_scale, base_wxyz) *
                                     extra_rotation.transpose();
    const Eigen::Matrix3f actual = CovarianceCalculator::Run(
        log_scale, Eigen::Vector4f(combined.w(), combined.x(), combined.y(), combined.z()));
    EXPECT_TRUE(actual.isApprox(expected, 1e-4f));
  }
}

TEST(CovarianceCalculator, QuaternionSignAndNormDoNotMatter) {
  const Eigen::Vector3f log_scale(-2.0f, -0.5f, 0.3f);
  const Eigen::Vector4f quaternion(0.3f, -0.4f, 0.5f, 0.7f);
  const Eigen::Matrix3f reference = CovarianceCalculator::Run(log_scale, quaternion);
  EXPECT_TRUE(CovarianceCalculator::Run(log_scale, -quaternion).isApprox(reference, 1e-5f));
  EXPECT_TRUE(CovarianceCalculator::Run(log_scale, 3.0f * quaternion).isApprox(reference, 1e-5f));
}

}  // namespace phase::core::geometry
