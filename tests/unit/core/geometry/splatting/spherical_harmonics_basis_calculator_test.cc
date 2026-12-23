#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"

#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/spherical_harmonics_evaluator.h"

namespace phase::core::geometry {

using Basis = SphericalHarmonicsBasisCalculator;

static Eigen::Vector3f RandomDirection(std::mt19937* engine) {
  std::uniform_real_distribution<float> distribution(-2.0f, 2.0f);
  return Eigen::Vector3f(distribution(*engine), distribution(*engine), distribution(*engine));
}

TEST(SphericalHarmonicsBasisCalculator, MatchesClosedFormOnAxes) {
  const Basis::BasisValues along_y = Basis::Run(Eigen::Vector3f(0.0f, 1.0f, 0.0f), 1);
  EXPECT_FLOAT_EQ(along_y[0], 0.28209479177387814f);
  EXPECT_FLOAT_EQ(along_y[1], -0.4886025119029199f);
  EXPECT_FLOAT_EQ(along_y[2], 0.0f);
  EXPECT_FLOAT_EQ(along_y[3], 0.0f);

  const Basis::BasisValues along_z = Basis::Run(Eigen::Vector3f(0.0f, 0.0f, 1.0f), 3);
  EXPECT_FLOAT_EQ(along_z[2], 0.4886025119029199f);
  EXPECT_FLOAT_EQ(along_z[6], 2.0f * 0.31539156525252005f);
  EXPECT_FLOAT_EQ(along_z[12], 2.0f * 0.3731763325901154f);
}

TEST(SphericalHarmonicsBasisCalculator, ValuesMatchEvaluator) {
  std::mt19937 engine(21u);
  constexpr float kProbe = 0.25f;
  for (int trial = 0; trial < 20; ++trial) {
    const Eigen::Vector3f direction = RandomDirection(&engine);
    const Eigen::Vector3f unit_direction = direction.normalized();
    for (int degree = 0; degree <= Basis::kMaximumDegree_; ++degree) {
      const Basis::BasisValues basis = Basis::Run(unit_direction, degree);
      for (int index = 0; index < Basis::kMaximumBasisCount_; ++index) {
        Eigen::RowVectorXf probe = Eigen::RowVectorXf::Zero(3 * Basis::kMaximumBasisCount_);
        probe(3 * index) = kProbe;
        const float evaluated =
            (SphericalHarmonicsEvaluator::Run(probe, degree, direction).x() - 0.5f) / kProbe;
        EXPECT_NEAR(basis[index], evaluated, 2e-6f) << "degree " << degree << " basis " << index;
      }
    }
  }
}

TEST(SphericalHarmonicsBasisCalculator, DirectionGradientsMatchFiniteDifferences) {
  std::mt19937 engine(22u);
  constexpr float kStep = 1e-3f;
  for (int trial = 0; trial < 20; ++trial) {
    const Eigen::Vector3f direction = RandomDirection(&engine);
    for (int degree = 0; degree <= Basis::kMaximumDegree_; ++degree) {
      Basis::BasisDirectionGradients gradients;
      Basis::Run(direction, degree, &gradients);
      for (int axis = 0; axis < 3; ++axis) {
        Eigen::Vector3f plus = direction;
        plus(axis) += kStep;
        Eigen::Vector3f minus = direction;
        minus(axis) -= kStep;
        const Basis::BasisValues plus_values = Basis::Run(plus, degree);
        const Basis::BasisValues minus_values = Basis::Run(minus, degree);
        for (int index = 0; index < Basis::kMaximumBasisCount_; ++index) {
          const double numeric = (static_cast<double>(plus_values[index]) - minus_values[index]) /
                                 (static_cast<double>(plus(axis)) - minus(axis));
          const double analytic = gradients[index](axis);
          EXPECT_NEAR(analytic, numeric,
                      1e-2 * std::max(std::abs(analytic), std::abs(numeric)) + 2e-3)
              << "degree " << degree << " basis " << index << " axis " << axis;
        }
      }
    }
  }
}

TEST(SphericalHarmonicsBasisCalculator, GradientRequestDoesNotChangeValues) {
  std::mt19937 engine(23u);
  for (int trial = 0; trial < 10; ++trial) {
    const Eigen::Vector3f direction = RandomDirection(&engine).normalized();
    for (int degree = 0; degree <= Basis::kMaximumDegree_; ++degree) {
      Basis::BasisDirectionGradients gradients;
      const Basis::BasisValues with_gradients = Basis::Run(direction, degree, &gradients);
      const Basis::BasisValues values_only = Basis::Run(direction, degree);
      EXPECT_EQ(with_gradients, values_only);
    }
  }
}

TEST(SphericalHarmonicsBasisCalculator, EntriesBeyondDegreeAreZero) {
  const Eigen::Vector3f direction = Eigen::Vector3f(0.3f, -0.5f, 0.8f).normalized();
  for (int degree = 0; degree <= Basis::kMaximumDegree_; ++degree) {
    Basis::BasisDirectionGradients gradients;
    gradients.fill(Eigen::Vector3f::Constant(7.0f));
    const Basis::BasisValues values = Basis::Run(direction, degree, &gradients);
    const int active_count = (degree + 1) * (degree + 1);
    EXPECT_TRUE(gradients[0].isZero(0.0f));
    for (int index = active_count; index < Basis::kMaximumBasisCount_; ++index) {
      EXPECT_EQ(values[index], 0.0f) << "degree " << degree << " basis " << index;
      EXPECT_TRUE(gradients[index].isZero(0.0f)) << "degree " << degree << " basis " << index;
    }
  }
}

TEST(SphericalHarmonicsBasisCalculator, ZeroDirectionKeepsBandZeroOnly) {
  const Basis::BasisValues values = Basis::Run(Eigen::Vector3f::Zero(), 3);
  EXPECT_FLOAT_EQ(values[0], 0.28209479177387814f);
  for (int index = 1; index < Basis::kMaximumBasisCount_; ++index) {
    EXPECT_EQ(values[index], 0.0f) << "basis " << index;
  }
}

TEST(SphericalHarmonicsBasisCalculator, RejectsDegreeOutsideRange) {
  EXPECT_THROW(Basis::Run(Eigen::Vector3f::UnitZ(), -1), std::invalid_argument);
  EXPECT_THROW(Basis::Run(Eigen::Vector3f::UnitZ(), 4), std::invalid_argument);
}

}  // namespace phase::core::geometry
