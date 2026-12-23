#include "core/geometry/splatting/spherical_harmonics_rotation_calculator.h"

#include <gtest/gtest.h>
#include <cstddef>
#include <numbers>
#include <random>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"

namespace phase::core::geometry {

struct SphericalHarmonicsRotationCalculatorTest {
  static constexpr int kRowCount_ = 5;
  static constexpr int kDirectionSampleCount_ = 64;
  static constexpr float kTolerance_ = 2e-4f;
};

static Eigen::Vector3f RawColor(const Eigen::MatrixXf& coefficients, Eigen::Index row, int degree,
                                const Eigen::Vector3f& direction) {
  const SphericalHarmonicsBasisCalculator::BasisValues basis =
      SphericalHarmonicsBasisCalculator::Run(direction, degree);
  Eigen::Vector3f color = Eigen::Vector3f::Zero();
  for (int basis_index = 0; basis_index < (degree + 1) * (degree + 1); ++basis_index) {
    for (int channel = 0; channel < 3; ++channel) {
      color(channel) += basis[static_cast<std::size_t>(basis_index)] *
                        coefficients(row, 3 * basis_index + channel);
    }
  }
  return color;
}

static Eigen::MatrixXf RandomCoefficients(std::mt19937& generator, int degree) {
  std::uniform_real_distribution<float> distribution(-1.0f, 1.0f);
  Eigen::MatrixXf coefficients(SphericalHarmonicsRotationCalculatorTest::kRowCount_,
                               3 * (degree + 1) * (degree + 1));
  for (Eigen::Index row = 0; row < coefficients.rows(); ++row) {
    for (Eigen::Index column = 0; column < coefficients.cols(); ++column) {
      coefficients(row, column) = distribution(generator);
    }
  }
  return coefficients;
}

static Eigen::Vector3f RandomDirection(std::mt19937& generator) {
  std::normal_distribution<float> distribution(0.0f, 1.0f);
  return Eigen::Vector3f(distribution(generator), distribution(generator), distribution(generator))
      .normalized();
}

static std::vector<Eigen::Matrix3f> Rotations() {
  return {
      Eigen::Matrix3f::Identity(),
      Eigen::AngleAxisf(0.5f * std::numbers::pi_v<float>, Eigen::Vector3f::UnitZ())
          .toRotationMatrix(),
      Eigen::AngleAxisf(0.3f, Eigen::Vector3f::UnitY()).toRotationMatrix(),
      Eigen::AngleAxisf(2.1f, Eigen::Vector3f(1.0f, -2.0f, 0.5f).normalized()).toRotationMatrix(),
      Eigen::AngleAxisf(std::numbers::pi_v<float>, Eigen::Vector3f(0.2f, 0.7f, -0.4f).normalized())
          .toRotationMatrix()};
}

TEST(SphericalHarmonicsRotationCalculator,
     RotatedCoefficientsShowAtEachDirectionWhatTheOriginalsShowedAtThatDirectionTurnedBack) {
  std::mt19937 generator(11);
  for (int degree = 0; degree <= SphericalHarmonicsBasisCalculator::kMaximumDegree_; ++degree) {
    for (const Eigen::Matrix3f& rotation : Rotations()) {
      const Eigen::MatrixXf coefficients = RandomCoefficients(generator, degree);
      const Eigen::MatrixXf rotated =
          SphericalHarmonicsRotationCalculator::Run(coefficients, degree, rotation);
      ASSERT_EQ(rotated.rows(), coefficients.rows());
      ASSERT_EQ(rotated.cols(), coefficients.cols());
      for (int sample = 0;
           sample < SphericalHarmonicsRotationCalculatorTest::kDirectionSampleCount_; ++sample) {
        const Eigen::Vector3f direction = RandomDirection(generator);
        const Eigen::Vector3f turned_back = rotation.transpose() * direction;
        for (Eigen::Index row = 0; row < coefficients.rows(); ++row) {
          const Eigen::Vector3f expected = RawColor(coefficients, row, degree, turned_back);
          const Eigen::Vector3f actual = RawColor(rotated, row, degree, direction);
          for (int channel = 0; channel < 3; ++channel) {
            EXPECT_NEAR(actual(channel), expected(channel),
                        SphericalHarmonicsRotationCalculatorTest::kTolerance_)
                << "degree " << degree << ", row " << row << ", channel " << channel;
          }
        }
      }
    }
  }
}

TEST(SphericalHarmonicsRotationCalculator, TheIdentityKeepsEveryCoefficient) {
  std::mt19937 generator(5);
  const Eigen::MatrixXf coefficients = RandomCoefficients(generator, 3);
  const Eigen::MatrixXf rotated =
      SphericalHarmonicsRotationCalculator::Run(coefficients, 3, Eigen::Matrix3f::Identity());
  EXPECT_TRUE(rotated.isApprox(coefficients, 1e-5f));
}

TEST(SphericalHarmonicsRotationCalculator, TheDirectionFreeBandNeverChanges) {
  std::mt19937 generator(7);
  const Eigen::MatrixXf coefficients = RandomCoefficients(generator, 2);
  const Eigen::Matrix3f rotation =
      Eigen::AngleAxisf(1.3f, Eigen::Vector3f(0.0f, 0.6f, 0.8f)).toRotationMatrix();
  const Eigen::MatrixXf rotated =
      SphericalHarmonicsRotationCalculator::Run(coefficients, 2, rotation);
  EXPECT_EQ(rotated.leftCols(3), coefficients.leftCols(3));
  EXPECT_EQ(SphericalHarmonicsRotationCalculator::Run(coefficients.leftCols(3), 0, rotation),
            coefficients.leftCols(3));
}

TEST(SphericalHarmonicsRotationCalculator, ARowTooShortForTheDegreeIsReturnedUnchanged) {
  std::mt19937 generator(3);
  const Eigen::MatrixXf coefficients = RandomCoefficients(generator, 1);
  const Eigen::Matrix3f rotation =
      Eigen::AngleAxisf(0.8f, Eigen::Vector3f::UnitX()).toRotationMatrix();
  EXPECT_EQ(SphericalHarmonicsRotationCalculator::Run(coefficients, 2, rotation), coefficients);
  EXPECT_EQ(SphericalHarmonicsRotationCalculator::Run(coefficients, 4, rotation), coefficients);
}

}  // namespace phase::core::geometry
