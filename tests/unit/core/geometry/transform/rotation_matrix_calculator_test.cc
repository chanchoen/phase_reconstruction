#include "core/geometry/transform/rotation_matrix_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <numbers>
#include <random>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

struct RotationMatrixCalculatorTest {
  static constexpr float kTolerance_ = 1e-5f;
};

static Eigen::Vector4f RandomQuaternion(std::mt19937& generator) {
  std::normal_distribution<float> distribution(0.0f, 1.0f);
  return Eigen::Vector4f(distribution(generator), distribution(generator), distribution(generator),
                         distribution(generator));
}

static Eigen::Vector4f ToWxyz(const Eigen::Quaternionf& quaternion) {
  return Eigen::Vector4f(quaternion.w(), quaternion.x(), quaternion.y(), quaternion.z());
}

TEST(RotationMatrixCalculator, IdentityQuaternionGivesIdentity) {
  const Eigen::Matrix3f rotation =
      RotationMatrixCalculator::Run(Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f));
  EXPECT_TRUE(
      rotation.isApprox(Eigen::Matrix3f::Identity(), RotationMatrixCalculatorTest::kTolerance_));
}

TEST(RotationMatrixCalculator, NinetyDegreesAboutZMapsXToY) {
  const float half_angle = 0.25f * std::numbers::pi_v<float>;
  const Eigen::Matrix3f rotation = RotationMatrixCalculator::Run(
      Eigen::Vector4f(std::cos(half_angle), 0.0f, 0.0f, std::sin(half_angle)));
  EXPECT_TRUE((rotation * Eigen::Vector3f::UnitX())
                  .isApprox(Eigen::Vector3f::UnitY(), RotationMatrixCalculatorTest::kTolerance_));
  EXPECT_TRUE((rotation * Eigen::Vector3f::UnitY())
                  .isApprox(-Eigen::Vector3f::UnitX(), RotationMatrixCalculatorTest::kTolerance_));
  EXPECT_TRUE((rotation * Eigen::Vector3f::UnitZ())
                  .isApprox(Eigen::Vector3f::UnitZ(), RotationMatrixCalculatorTest::kTolerance_));
}

TEST(RotationMatrixCalculator, NonNormalizedInputIsTolerated) {
  std::mt19937 generator(7);
  for (int sample = 0; sample < 32; ++sample) {
    const Eigen::Vector4f quaternion = RandomQuaternion(generator);
    const Eigen::Matrix3f reference = RotationMatrixCalculator::Run(quaternion.normalized());
    EXPECT_TRUE(RotationMatrixCalculator::Run(7.5f * quaternion)
                    .isApprox(reference, RotationMatrixCalculatorTest::kTolerance_));
    EXPECT_TRUE(RotationMatrixCalculator::Run(0.01f * quaternion)
                    .isApprox(reference, RotationMatrixCalculatorTest::kTolerance_));
  }
}

TEST(RotationMatrixCalculator, AntipodalQuaternionsGiveSameRotation) {
  std::mt19937 generator(11);
  for (int sample = 0; sample < 32; ++sample) {
    const Eigen::Vector4f quaternion = RandomQuaternion(generator);
    EXPECT_TRUE(RotationMatrixCalculator::Run(quaternion)
                    .isApprox(RotationMatrixCalculator::Run(-quaternion),
                              RotationMatrixCalculatorTest::kTolerance_));
  }
}

TEST(RotationMatrixCalculator, MatchesEigenQuaternionReference) {
  std::mt19937 generator(13);
  for (int sample = 0; sample < 64; ++sample) {
    const Eigen::Vector4f wxyz = RandomQuaternion(generator).normalized();
    const Eigen::Quaternionf reference(wxyz(0), wxyz(1), wxyz(2), wxyz(3));
    EXPECT_TRUE(RotationMatrixCalculator::Run(wxyz).isApprox(
        reference.toRotationMatrix(), RotationMatrixCalculatorTest::kTolerance_));
  }
}

TEST(RotationMatrixCalculator, CompositionMatchesQuaternionProduct) {
  std::mt19937 generator(17);
  for (int sample = 0; sample < 64; ++sample) {
    const Eigen::Vector4f first_wxyz = RandomQuaternion(generator).normalized();
    const Eigen::Vector4f second_wxyz = RandomQuaternion(generator).normalized();
    const Eigen::Quaternionf first(first_wxyz(0), first_wxyz(1), first_wxyz(2), first_wxyz(3));
    const Eigen::Quaternionf second(second_wxyz(0), second_wxyz(1), second_wxyz(2), second_wxyz(3));
    const Eigen::Matrix3f composed =
        RotationMatrixCalculator::Run(first_wxyz) * RotationMatrixCalculator::Run(second_wxyz);
    EXPECT_TRUE(RotationMatrixCalculator::Run(ToWxyz(first * second))
                    .isApprox(composed, RotationMatrixCalculatorTest::kTolerance_));
  }
}

TEST(RotationMatrixCalculator, ResultIsProperOrthonormal) {
  std::mt19937 generator(19);
  for (int sample = 0; sample < 64; ++sample) {
    const Eigen::Matrix3f rotation = RotationMatrixCalculator::Run(RandomQuaternion(generator));
    EXPECT_TRUE(
        (rotation * rotation.transpose())
            .isApprox(Eigen::Matrix3f::Identity(), RotationMatrixCalculatorTest::kTolerance_));
    EXPECT_NEAR(rotation.determinant(), 1.0f, RotationMatrixCalculatorTest::kTolerance_);
  }
}

TEST(RotationMatrixCalculator, DegenerateQuaternionGivesIdentity) {
  EXPECT_TRUE(
      RotationMatrixCalculator::Run(Eigen::Vector4f::Zero())
          .isApprox(Eigen::Matrix3f::Identity(), RotationMatrixCalculatorTest::kTolerance_));
  const float nan = std::numeric_limits<float>::quiet_NaN();
  EXPECT_TRUE(
      RotationMatrixCalculator::Run(Eigen::Vector4f(nan, 0.0f, 0.0f, 0.0f))
          .isApprox(Eigen::Matrix3f::Identity(), RotationMatrixCalculatorTest::kTolerance_));
}

}  // namespace phase::core::geometry
