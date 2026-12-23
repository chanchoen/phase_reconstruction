#include "core/geometry/splatting/spherical_harmonics_gradient_calculator.h"

#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"
#include "core/geometry/splatting/spherical_harmonics_evaluator.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

struct SphericalHarmonicsGradientCalculatorTest {
  static constexpr int kMaximumDegree_ = 3;
  static constexpr int kColumns_ = 3 *
                                   (SphericalHarmonicsGradientCalculatorTest::kMaximumDegree_ + 1) *
                                   (SphericalHarmonicsGradientCalculatorTest::kMaximumDegree_ + 1);
};

static Eigen::RowVectorXf RandomCoefficients(test_support::UniformSampler* sampler) {
  Eigen::RowVectorXf coefficients(SphericalHarmonicsGradientCalculatorTest::kColumns_);
  for (int column = 0; column < SphericalHarmonicsGradientCalculatorTest::kColumns_; ++column) {
    coefficients(column) = sampler->Sample(-0.3f, 0.3f);
  }
  return coefficients;
}

static Eigen::Vector3f RandomDirection(test_support::UniformSampler* sampler) {
  Eigen::Vector3f direction;
  for (int axis = 0; axis < 3; ++axis) {
    direction(axis) = sampler->Sample(-2.0f, 2.0f);
  }
  return direction;
}

TEST(SphericalHarmonicsGradientCalculator, BasisMatchesEvaluator) {
  test_support::UniformSampler sampler(11u);
  constexpr float kProbe = 0.25f;
  for (int trial = 0; trial < 20; ++trial) {
    const Eigen::Vector3f direction = RandomDirection(&sampler);
    for (int degree = 0; degree <= SphericalHarmonicsGradientCalculatorTest::kMaximumDegree_;
         ++degree) {
      const SphericalHarmonicsGradient gradient = *SphericalHarmonicsGradientCalculator::Run(
          Eigen::RowVectorXf::Zero(SphericalHarmonicsGradientCalculatorTest::kColumns_), degree,
          direction, Eigen::Vector3f(1.0f, 0.0f, 0.0f));
      for (int basis = 0;
           basis < (SphericalHarmonicsGradientCalculatorTest::kMaximumDegree_ + 1) *
                       (SphericalHarmonicsGradientCalculatorTest::kMaximumDegree_ + 1);
           ++basis) {
        Eigen::RowVectorXf probe =
            Eigen::RowVectorXf::Zero(SphericalHarmonicsGradientCalculatorTest::kColumns_);
        probe(3 * basis) = kProbe;
        const float evaluated =
            (geometry::SphericalHarmonicsEvaluator::Run(probe, degree, direction).x() - 0.5f) /
            kProbe;
        EXPECT_NEAR(gradient.coefficients()(3 * basis), evaluated, 2e-6f)
            << "degree " << degree << " basis " << basis;
        EXPECT_EQ(gradient.coefficients()(3 * basis + 1), 0.0f);
      }
    }
  }
}

TEST(SphericalHarmonicsGradientCalculator, UsesPublicBasisCalculator) {
  using Basis = geometry::SphericalHarmonicsBasisCalculator;
  test_support::UniformSampler sampler(16u);
  for (int trial = 0; trial < 20; ++trial) {
    const Eigen::Vector3f direction = RandomDirection(&sampler);
    const float direction_norm = direction.norm();
    const Eigen::Vector3f unit_direction = Eigen::Vector3f(direction / direction_norm);
    for (int degree = 0; degree <= SphericalHarmonicsGradientCalculatorTest::kMaximumDegree_;
         ++degree) {
      Basis::BasisDirectionGradients basis_gradients;
      const Basis::BasisValues basis = Basis::Run(unit_direction, degree, &basis_gradients);
      const SphericalHarmonicsGradient unit_upstream = *SphericalHarmonicsGradientCalculator::Run(
          Eigen::RowVectorXf::Zero(SphericalHarmonicsGradientCalculatorTest::kColumns_), degree,
          direction, Eigen::Vector3f::Ones());
      for (int index = 0; index < Basis::kMaximumBasisCount_; ++index) {
        for (int channel = 0; channel < 3; ++channel) {
          EXPECT_EQ(unit_upstream.coefficients()(3 * index + channel), basis[index])
              << "degree " << degree << " basis " << index;
        }
      }

      const Eigen::RowVectorXf coefficients = RandomCoefficients(&sampler);
      const Eigen::Vector3f red_only(1.0f, 0.0f, 0.0f);
      const SphericalHarmonicsGradient gradient =
          *SphericalHarmonicsGradientCalculator::Run(coefficients, degree, direction, red_only);
      if (geometry::SphericalHarmonicsEvaluator::Run(coefficients, degree, direction).x() <= 0.0f) {
        continue;
      }
      Eigen::Vector3f unit_direction_gradient = Eigen::Vector3f::Zero();
      for (int index = 0; index < Basis::kMaximumBasisCount_; ++index) {
        unit_direction_gradient += coefficients(3 * index) * basis_gradients[index];
      }
      const Eigen::Vector3f expected =
          (unit_direction_gradient - unit_direction * unit_direction.dot(unit_direction_gradient)) /
          direction_norm;
      EXPECT_TRUE(gradient.view_direction().isApprox(expected, 1e-5f))
          << "degree " << degree << ": " << gradient.view_direction().transpose() << " vs "
          << expected.transpose();
    }
  }
}

TEST(SphericalHarmonicsGradientCalculator, DirectionGradientMatchesFiniteDifferences) {
  test_support::UniformSampler sampler(12u);
  constexpr float kStep = 1e-3f;
  for (int trial = 0; trial < 20; ++trial) {
    const Eigen::RowVectorXf coefficients = RandomCoefficients(&sampler);
    const Eigen::Vector3f direction = RandomDirection(&sampler);
    Eigen::Vector3f color_gradient;
    for (int channel = 0; channel < 3; ++channel) {
      color_gradient(channel) = sampler.Sample(-1.0f, 1.0f);
    }
    for (int degree = 0; degree <= SphericalHarmonicsGradientCalculatorTest::kMaximumDegree_;
         ++degree) {
      const SphericalHarmonicsGradient gradient = *SphericalHarmonicsGradientCalculator::Run(
          coefficients, degree, direction, color_gradient);
      for (int axis = 0; axis < 3; ++axis) {
        Eigen::Vector3f plus = direction;
        plus(axis) += kStep;
        Eigen::Vector3f minus = direction;
        minus(axis) -= kStep;
        const double numeric =
            static_cast<double>(color_gradient.dot(
                geometry::SphericalHarmonicsEvaluator::Run(coefficients, degree, plus) -
                geometry::SphericalHarmonicsEvaluator::Run(coefficients, degree, minus))) /
            (static_cast<double>(plus(axis)) - minus(axis));
        const double analytic = gradient.view_direction()(axis);
        EXPECT_NEAR(analytic, numeric,
                    1e-2 * std::max(std::abs(analytic), std::abs(numeric)) + 2e-4)
            << "degree " << degree << " axis " << axis;
      }
    }
  }
}

TEST(SphericalHarmonicsGradientCalculator, ClampedChannelPassesNoGradient) {
  test_support::UniformSampler sampler(13u);
  Eigen::RowVectorXf coefficients = RandomCoefficients(&sampler);
  coefficients(1) = -10.0f;
  const Eigen::Vector3f direction(0.3f, -0.5f, 0.8f);
  ASSERT_EQ(geometry::SphericalHarmonicsEvaluator::Run(coefficients, 3, direction).y(), 0.0f);

  const SphericalHarmonicsGradient green_only = *SphericalHarmonicsGradientCalculator::Run(
      coefficients, 3, direction, Eigen::Vector3f(0.0f, 1.0f, 0.0f));
  EXPECT_TRUE(green_only.coefficients().isZero(0.0f));
  EXPECT_TRUE(green_only.view_direction().isZero(0.0f));
}

TEST(SphericalHarmonicsGradientCalculator, ZeroDirectionKeepsBandZeroOnly) {
  test_support::UniformSampler sampler(14u);
  const Eigen::RowVectorXf coefficients = RandomCoefficients(&sampler);
  const SphericalHarmonicsGradient gradient = *SphericalHarmonicsGradientCalculator::Run(
      coefficients, 3, Eigen::Vector3f::Zero(), Eigen::Vector3f::Ones());
  EXPECT_NEAR(gradient.coefficients()(0), test_support::ShBasis::kDc_, 1e-7f);
  EXPECT_TRUE(gradient.coefficients()
                  .tail(SphericalHarmonicsGradientCalculatorTest::kColumns_ - 3)
                  .isZero(0.0f));
  EXPECT_TRUE(gradient.view_direction().isZero(0.0f));
}

TEST(SphericalHarmonicsGradientCalculator, CoefficientsBeyondActiveDegreeGetZero) {
  test_support::UniformSampler sampler(15u);
  const Eigen::RowVectorXf coefficients = RandomCoefficients(&sampler);
  const SphericalHarmonicsGradient gradient = *SphericalHarmonicsGradientCalculator::Run(
      coefficients, 1, Eigen::Vector3f(1.0f, 2.0f, 3.0f), Eigen::Vector3f::Ones());
  ASSERT_EQ(gradient.coefficients().size(), SphericalHarmonicsGradientCalculatorTest::kColumns_);
  EXPECT_FALSE(gradient.coefficients().head(12).isZero(0.0f));
  EXPECT_TRUE(gradient.coefficients()
                  .tail(SphericalHarmonicsGradientCalculatorTest::kColumns_ - 12)
                  .isZero(0.0f));
}

}  // namespace phase::core::geometry
