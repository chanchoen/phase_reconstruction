#include "core/geometry/splatting/spherical_harmonics_evaluator.h"

#include <gtest/gtest.h>
#include <array>
#include <cmath>
#include <numbers>
#include <random>
#include <stdexcept>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

struct SphericalHarmonicsEvaluatorTest {
  static constexpr int kCoefficientCount_ = 48;
};

static std::array<double, 16> ReferenceBasis(const Eigen::Vector3d& direction) {
  const double pi = std::numbers::pi;
  const double x = direction.x();
  const double y = direction.y();
  const double z = direction.z();
  std::array<double, 16> basis{};
  basis[0] = 0.5 * std::sqrt(1.0 / pi);
  basis[1] = -std::sqrt(3.0 / (4.0 * pi)) * y;
  basis[2] = std::sqrt(3.0 / (4.0 * pi)) * z;
  basis[3] = -std::sqrt(3.0 / (4.0 * pi)) * x;
  basis[4] = 0.5 * std::sqrt(15.0 / pi) * x * y;
  basis[5] = -0.5 * std::sqrt(15.0 / pi) * y * z;
  basis[6] = 0.25 * std::sqrt(5.0 / pi) * (3.0 * z * z - 1.0);
  basis[7] = -0.5 * std::sqrt(15.0 / pi) * x * z;
  basis[8] = 0.25 * std::sqrt(15.0 / pi) * (x * x - y * y);
  basis[9] = -0.25 * std::sqrt(35.0 / (2.0 * pi)) * y * (3.0 * x * x - y * y);
  basis[10] = 0.5 * std::sqrt(105.0 / pi) * x * y * z;
  basis[11] = -0.25 * std::sqrt(21.0 / (2.0 * pi)) * y * (5.0 * z * z - 1.0);
  basis[12] = 0.25 * std::sqrt(7.0 / pi) * z * (5.0 * z * z - 3.0);
  basis[13] = -0.25 * std::sqrt(21.0 / (2.0 * pi)) * x * (5.0 * z * z - 1.0);
  basis[14] = 0.25 * std::sqrt(105.0 / pi) * z * (x * x - y * y);
  basis[15] = -0.25 * std::sqrt(35.0 / (2.0 * pi)) * x * (x * x - 3.0 * y * y);
  return basis;
}

static Eigen::Vector3d ReferenceColor(const Eigen::RowVectorXf& coefficients, int degree,
                                      const Eigen::Vector3d& direction) {
  const std::array<double, 16> basis = ReferenceBasis(direction.normalized());
  Eigen::Vector3d color = Eigen::Vector3d::Constant(0.5);
  for (int basis_index = 0; basis_index < (degree + 1) * (degree + 1); ++basis_index) {
    for (int channel = 0; channel < 3; ++channel) {
      color(channel) += basis[basis_index] * coefficients(3 * basis_index + channel);
    }
  }
  return color.cwiseMax(0.0);
}

static Eigen::Vector3f RandomDirection(std::mt19937& generator) {
  std::normal_distribution<float> distribution(0.0f, 1.0f);
  return Eigen::Vector3f(distribution(generator), distribution(generator), distribution(generator))
      .normalized();
}

static Eigen::RowVectorXf RandomCoefficients(std::mt19937& generator, float magnitude) {
  std::uniform_real_distribution<float> distribution(-magnitude, magnitude);
  Eigen::RowVectorXf coefficients(SphericalHarmonicsEvaluatorTest::kCoefficientCount_);
  for (int column = 0; column < SphericalHarmonicsEvaluatorTest::kCoefficientCount_; ++column) {
    coefficients(column) = distribution(generator);
  }
  return coefficients;
}

TEST(SphericalHarmonicsEvaluator, DegreeZeroIsDirectionIndependent) {
  Eigen::RowVectorXf coefficients(3);
  coefficients << 0.7f, -0.4f, 1.3f;
  const float band_zero = 0.28209479177387814f;
  const Eigen::Vector3f expected(0.5f + band_zero * 0.7f, 0.5f + band_zero * -0.4f,
                                 0.5f + band_zero * 1.3f);
  std::mt19937 generator(47);
  for (int sample = 0; sample < 16; ++sample) {
    const Eigen::Vector3f color =
        SphericalHarmonicsEvaluator::Run(coefficients, 0, RandomDirection(generator));
    EXPECT_FLOAT_EQ(color.x(), expected.x());
    EXPECT_FLOAT_EQ(color.y(), expected.y());
    EXPECT_FLOAT_EQ(color.z(), expected.z());
  }
}

TEST(SphericalHarmonicsEvaluator, OddBandsFlipSignAndEvenBandsAreSymmetric) {
  std::mt19937 generator(53);
  for (int sample = 0; sample < 32; ++sample) {
    const Eigen::RowVectorXf all = RandomCoefficients(generator, 0.05f);
    Eigen::RowVectorXf odd =
        Eigen::RowVectorXf::Zero(SphericalHarmonicsEvaluatorTest::kCoefficientCount_);
    Eigen::RowVectorXf even =
        Eigen::RowVectorXf::Zero(SphericalHarmonicsEvaluatorTest::kCoefficientCount_);
    odd.segment(3, 9) = all.segment(3, 9);
    odd.segment(27, 21) = all.segment(27, 21);
    even.segment(12, 15) = all.segment(12, 15);
    const Eigen::Vector3f direction = RandomDirection(generator);

    const Eigen::Vector3f odd_forward = SphericalHarmonicsEvaluator::Run(odd, 3, direction);
    const Eigen::Vector3f odd_backward = SphericalHarmonicsEvaluator::Run(odd, 3, -direction);
    EXPECT_LT((odd_forward + odd_backward - Eigen::Vector3f::Ones()).cwiseAbs().maxCoeff(), 1e-6f);
    EXPECT_GT((odd_forward - odd_backward).cwiseAbs().maxCoeff(), 1e-4f);

    const Eigen::Vector3f even_forward = SphericalHarmonicsEvaluator::Run(even, 3, direction);
    const Eigen::Vector3f even_backward = SphericalHarmonicsEvaluator::Run(even, 3, -direction);
    EXPECT_TRUE(even_forward.isApprox(even_backward, 1e-6f));
  }
}

TEST(SphericalHarmonicsEvaluator, DegreeOneIsLinearInDirection) {
  Eigen::RowVectorXf coefficients = Eigen::RowVectorXf::Zero(12);
  coefficients(3 * 3 + 0) = 0.2f;
  const float band_one = 0.4886025119029199f;
  const Eigen::Vector3f toward_x =
      SphericalHarmonicsEvaluator::Run(coefficients, 1, Eigen::Vector3f::UnitX());
  const Eigen::Vector3f away_x =
      SphericalHarmonicsEvaluator::Run(coefficients, 1, -Eigen::Vector3f::UnitX());
  EXPECT_FLOAT_EQ(toward_x.x(), 0.5f - band_one * 0.2f);
  EXPECT_FLOAT_EQ(away_x.x(), 0.5f + band_one * 0.2f);
  EXPECT_FLOAT_EQ(toward_x.y(), 0.5f);
  EXPECT_FLOAT_EQ(SphericalHarmonicsEvaluator::Run(coefficients, 1, Eigen::Vector3f::UnitZ()).x(),
                  0.5f);
}

TEST(SphericalHarmonicsEvaluator, MatchesIndependentReferenceForAllDegrees) {
  std::mt19937 generator(59);
  for (int degree = 0; degree <= 3; ++degree) {
    for (int sample = 0; sample < 64; ++sample) {
      const Eigen::RowVectorXf coefficients = RandomCoefficients(generator, 1.0f);
      const Eigen::Vector3f direction = RandomDirection(generator);
      const Eigen::Vector3f color =
          SphericalHarmonicsEvaluator::Run(coefficients, degree, direction);
      const Eigen::Vector3d expected =
          ReferenceColor(coefficients, degree, direction.cast<double>());
      for (int channel = 0; channel < 3; ++channel) {
        EXPECT_NEAR(color(channel), expected(channel), 2e-5);
      }
    }
  }
}

TEST(SphericalHarmonicsEvaluator, BasisIsOrthonormalOverSphere) {
  constexpr int kBasisCount = 16;
  constexpr int kSampleCount = 40000;
  constexpr float kProbeCoefficient = 0.1f;
  const double golden_angle = std::numbers::pi * (3.0 - std::sqrt(5.0));
  Eigen::Matrix<double, kBasisCount, kBasisCount> gram =
      Eigen::Matrix<double, kBasisCount, kBasisCount>::Zero();
  for (int sample = 0; sample < kSampleCount; ++sample) {
    const double z = 1.0 - (2.0 * sample + 1.0) / kSampleCount;
    const double ring_radius = std::sqrt(1.0 - z * z);
    const double azimuth = golden_angle * sample;
    const Eigen::Vector3f direction(static_cast<float>(ring_radius * std::cos(azimuth)),
                                    static_cast<float>(ring_radius * std::sin(azimuth)),
                                    static_cast<float>(z));
    Eigen::Matrix<double, kBasisCount, 1> values;
    for (int basis_index = 0; basis_index < kBasisCount; ++basis_index) {
      Eigen::RowVectorXf probe =
          Eigen::RowVectorXf::Zero(SphericalHarmonicsEvaluatorTest::kCoefficientCount_);
      probe(3 * basis_index) = kProbeCoefficient;
      const float red = SphericalHarmonicsEvaluator::Run(probe, 3, direction).x();
      values(basis_index) = (static_cast<double>(red) - 0.5) / kProbeCoefficient;
    }
    gram += values * values.transpose();
  }
  gram *= 4.0 * std::numbers::pi / kSampleCount;
  for (int row = 0; row < kBasisCount; ++row) {
    for (int column = 0; column < kBasisCount; ++column) {
      EXPECT_NEAR(gram(row, column), row == column ? 1.0 : 0.0, 2e-3)
          << "basis pair (" << row << ", " << column << ")";
    }
  }
}

TEST(SphericalHarmonicsEvaluator, ExtraCoefficientsBeyondDegreeAreIgnored) {
  std::mt19937 generator(61);
  const Eigen::RowVectorXf coefficients = RandomCoefficients(generator, 0.5f);
  Eigen::RowVectorXf truncated =
      Eigen::RowVectorXf::Zero(SphericalHarmonicsEvaluatorTest::kCoefficientCount_);
  truncated.head(12) = coefficients.head(12);
  const Eigen::Vector3f direction = RandomDirection(generator);
  EXPECT_TRUE(SphericalHarmonicsEvaluator::Run(coefficients, 1, direction)
                  .isApprox(SphericalHarmonicsEvaluator::Run(truncated, 3, direction), 1e-6f));
}

TEST(SphericalHarmonicsEvaluator, ReadsStridedRowOfGaussianSet) {
  std::mt19937 generator(67);
  domain::splat::GaussianSet gaussians;
  gaussians.set_sh_degree(3);
  gaussians.sh_coefficients() =
      Eigen::MatrixXf::Random(5, SphericalHarmonicsEvaluatorTest::kCoefficientCount_);
  const Eigen::Vector3f direction = RandomDirection(generator);
  const Eigen::MatrixXf& sh_coefficients = gaussians.sh_coefficients();
  for (int gaussian = 0; gaussian < 5; ++gaussian) {
    const Eigen::RowVectorXf copied_row = sh_coefficients.row(gaussian);
    const Eigen::Vector3f from_view =
        SphericalHarmonicsEvaluator::Run(sh_coefficients.row(gaussian), 3, direction);
    EXPECT_EQ(from_view, SphericalHarmonicsEvaluator::Run(copied_row, 3, direction));
  }
}

TEST(SphericalHarmonicsEvaluator, NonUnitDirectionIsNormalized) {
  std::mt19937 generator(71);
  const Eigen::RowVectorXf coefficients = RandomCoefficients(generator, 0.5f);
  const Eigen::Vector3f direction = RandomDirection(generator);
  EXPECT_TRUE(SphericalHarmonicsEvaluator::Run(coefficients, 3, 12.5f * direction)
                  .isApprox(SphericalHarmonicsEvaluator::Run(coefficients, 3, direction), 1e-5f));
}

TEST(SphericalHarmonicsEvaluator, NegativeColorIsClampedToZero) {
  Eigen::RowVectorXf coefficients(3);
  coefficients << -5.0f, 0.0f, 5.0f;
  const Eigen::Vector3f color =
      SphericalHarmonicsEvaluator::Run(coefficients, 0, Eigen::Vector3f::UnitX());
  EXPECT_EQ(color.x(), 0.0f);
  EXPECT_FLOAT_EQ(color.y(), 0.5f);
  EXPECT_GT(color.z(), 1.0f);
}

TEST(SphericalHarmonicsEvaluator, RejectsInvalidDegreeOrShortRow) {
  const Eigen::RowVectorXf coefficients = Eigen::RowVectorXf::Zero(12);
  EXPECT_THROW(SphericalHarmonicsEvaluator::Run(coefficients, -1, Eigen::Vector3f::UnitX()),
               std::invalid_argument);
  EXPECT_THROW(SphericalHarmonicsEvaluator::Run(coefficients, 4, Eigen::Vector3f::UnitX()),
               std::invalid_argument);
  EXPECT_THROW(SphericalHarmonicsEvaluator::Run(coefficients, 2, Eigen::Vector3f::UnitX()),
               std::invalid_argument);
  EXPECT_NO_THROW(SphericalHarmonicsEvaluator::Run(coefficients, 1, Eigen::Vector3f::UnitX()));
}

}  // namespace phase::core::geometry
