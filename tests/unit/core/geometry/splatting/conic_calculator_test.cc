#include "core/geometry/splatting/conic_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <random>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

static Eigen::Matrix2f UnpackConic(const Eigen::Vector3f& conic) {
  Eigen::Matrix2f inverse;
  inverse << conic.x(), conic.y(), conic.y(), conic.z();
  return inverse;
}

static Eigen::Matrix2f RandomCovariance(std::mt19937& generator) {
  std::uniform_real_distribution<float> angle_distribution(0.0f, 6.2831853f);
  std::uniform_real_distribution<float> variance_distribution(0.3f, 400.0f);
  const Eigen::Matrix2f rotation = Eigen::Rotation2Df(angle_distribution(generator)).matrix();
  const Eigen::Vector2f variances(variance_distribution(generator),
                                  variance_distribution(generator));
  return rotation * variances.asDiagonal() * rotation.transpose();
}

TEST(ConicCalculator, ConicIsInverseOfCovariance) {
  std::mt19937 generator(43);
  for (int sample = 0; sample < 64; ++sample) {
    const Eigen::Matrix2f covariance = RandomCovariance(generator);
    const ScreenConic result = ConicCalculator::Run(covariance);
    ASSERT_TRUE(result.is_valid());
    EXPECT_TRUE(
        (UnpackConic(result.conic()) * covariance).isApprox(Eigen::Matrix2f::Identity(), 1e-4f));
    EXPECT_NEAR(result.determinant(), covariance.determinant(),
                1e-4f * std::abs(covariance.determinant()));
  }
}

TEST(ConicCalculator, InvertingTheConicRecoversCovariance) {
  Eigen::Matrix2f covariance;
  covariance << 9.0f, 2.0f, 2.0f, 4.0f;
  const ScreenConic result = ConicCalculator::Run(covariance);
  ASSERT_TRUE(result.is_valid());
  EXPECT_FLOAT_EQ(result.determinant(), 32.0f);
  EXPECT_TRUE(
      result.conic().isApprox(Eigen::Vector3f(4.0f / 32.0f, -2.0f / 32.0f, 9.0f / 32.0f), 1e-6f));
  EXPECT_TRUE(UnpackConic(result.conic()).inverse().isApprox(covariance, 1e-5f));
}

TEST(ConicCalculator, RadiusIsThreeSigmaOfMajorAxis) {
  Eigen::Matrix2f diagonal;
  diagonal << 4.0f, 0.0f, 0.0f, 1.0f;
  EXPECT_FLOAT_EQ(ConicCalculator::Run(diagonal).radius_pixels(), 6.0f);

  const Eigen::Matrix2f rotation = Eigen::Rotation2Df(0.7f).matrix();
  const Eigen::Matrix2f rotated =
      rotation * Eigen::Vector2f(25.0f, 2.0f).asDiagonal() * rotation.transpose();
  EXPECT_NEAR(ConicCalculator::Run(rotated).radius_pixels(), 15.0f, 1e-4f);
}

TEST(ConicCalculator, RejectsNonPositiveDefiniteInput) {
  EXPECT_FALSE(ConicCalculator::Run(Eigen::Matrix2f::Zero()).is_valid());
  EXPECT_FALSE(ConicCalculator::Run(-Eigen::Matrix2f::Identity()).is_valid());

  Eigen::Matrix2f singular;
  singular << 1.0f, 1.0f, 1.0f, 1.0f;
  EXPECT_FALSE(ConicCalculator::Run(singular).is_valid());

  Eigen::Matrix2f indefinite;
  indefinite << 1.0f, 2.0f, 2.0f, 1.0f;
  EXPECT_FALSE(ConicCalculator::Run(indefinite).is_valid());

  Eigen::Matrix2f negative_diagonal_positive_determinant;
  negative_diagonal_positive_determinant << -2.0f, 0.0f, 0.0f, -3.0f;
  EXPECT_FALSE(ConicCalculator::Run(negative_diagonal_positive_determinant).is_valid());
}

TEST(ConicCalculator, RejectsNonFiniteInput) {
  Eigen::Matrix2f covariance = Eigen::Matrix2f::Identity();
  covariance(0, 1) = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(ConicCalculator::Run(covariance).is_valid());
  covariance(0, 1) = 0.0f;
  covariance(1, 1) = std::numeric_limits<float>::infinity();
  EXPECT_FALSE(ConicCalculator::Run(covariance).is_valid());
}

}  // namespace phase::core::geometry
