#include "core/geometry/transform/rotation_converter.h"

#include <gtest/gtest.h>

#include <cmath>
#include <random>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/rigid_transform.h"

namespace phase::core::geometry {

static Eigen::Vector4d RandomQuaternion(std::mt19937* generator) {
  std::normal_distribution<double> distribution(0.0, 1.0);
  return Eigen::Vector4d(distribution(*generator), distribution(*generator),
                         distribution(*generator), distribution(*generator));
}

static domain::geometry::RigidTransform RandomTransform(std::mt19937* generator) {
  std::normal_distribution<float> distribution(0.0f, 1.0f);
  domain::geometry::RigidTransform transform;
  transform.rotation() = RotationConverter::ToQuaternion(
      Eigen::Matrix3f(RotationConverter::ToMatrix(RandomQuaternion(generator)).cast<float>()));
  transform.translation() =
      Eigen::Vector3f(distribution(*generator), distribution(*generator), distribution(*generator));
  return transform;
}

TEST(RotationConverter, IdentityQuaternionGivesIdentityMatrix) {
  constexpr double kTolerance = 1e-9;
  EXPECT_TRUE(RotationConverter::ToMatrix(Eigen::Vector4d(1.0, 0.0, 0.0, 0.0))
                  .isApprox(Eigen::Matrix3d::Identity(), kTolerance));
}

TEST(RotationConverter, ZeroQuaternionGivesIdentityMatrix) {
  constexpr double kTolerance = 1e-9;
  EXPECT_TRUE(RotationConverter::ToMatrix(Eigen::Vector4d(Eigen::Vector4d::Zero()))
                  .isApprox(Eigen::Matrix3d::Identity(), kTolerance));
}

TEST(RotationConverter, QuarterTurnAboutZMapsXToY) {
  constexpr double kTolerance = 1e-9;
  const double half = 0.5 * std::acos(-1.0) / 2.0;
  const Eigen::Matrix3d rotation =
      RotationConverter::ToMatrix(Eigen::Vector4d(std::cos(half), 0.0, 0.0, std::sin(half)));
  EXPECT_TRUE((rotation * Eigen::Vector3d::UnitX()).isApprox(Eigen::Vector3d::UnitY(), kTolerance));
}

TEST(RotationConverter, UnnormalizedQuaternionGivesTheSameRotationAsItsUnit) {
  constexpr double kTolerance = 1e-9;
  const Eigen::Vector4d quaternion(0.3, -0.2, 0.9, 0.1);
  EXPECT_TRUE(RotationConverter::ToMatrix(Eigen::Vector4d(4.0 * quaternion))
                  .isApprox(RotationConverter::ToMatrix(quaternion.normalized()), kTolerance));
}

TEST(RotationConverter, MatrixRoundTripReturnsTheCanonicalQuaternion) {
  std::mt19937 generator(7);
  for (int trial = 0; trial < 100; ++trial) {
    Eigen::Vector4d quaternion = RandomQuaternion(&generator).normalized();
    if (quaternion(0) < 0.0) {
      quaternion = -quaternion;
    }
    const Eigen::Vector4d round_trip =
        RotationConverter::ToQuaternion(RotationConverter::ToMatrix(quaternion));
    EXPECT_GE(round_trip(0), 0.0);
    EXPECT_TRUE(round_trip.isApprox(quaternion, 1e-9));
  }
}

TEST(RotationConverter, ComposeAppliesTheInnerTransformFirst) {
  constexpr float kFloatTolerance = 1e-5f;
  std::mt19937 generator(11);
  const domain::geometry::RigidTransform outer = RandomTransform(&generator);
  const domain::geometry::RigidTransform inner = RandomTransform(&generator);
  const Eigen::Vector3f point(0.4f, -1.2f, 2.5f);
  const Eigen::Matrix4f expected =
      RotationConverter::ToMatrix(outer) * RotationConverter::ToMatrix(inner);
  const Eigen::Matrix4f composed =
      RotationConverter::ToMatrix(RotationConverter::Compose(outer, inner));
  EXPECT_TRUE(composed.isApprox(expected, kFloatTolerance));
  EXPECT_TRUE(RotationConverter::Compose(outer, inner).IsValid());
  EXPECT_TRUE(
      (composed * point.homogeneous()).isApprox(expected * point.homogeneous(), kFloatTolerance));
}

TEST(RotationConverter, InverseComposesToIdentity) {
  std::mt19937 generator(13);
  for (int trial = 0; trial < 20; ++trial) {
    const domain::geometry::RigidTransform transform = RandomTransform(&generator);
    const domain::geometry::RigidTransform identity =
        RotationConverter::Compose(transform, RotationConverter::Inverse(transform));
    EXPECT_TRUE(RotationConverter::ToMatrix(identity).isApprox(Eigen::Matrix4f::Identity(), 1e-4f));
    EXPECT_NEAR(identity.translation().norm(), 0.0f, 1e-4f);
  }
}

TEST(RotationConverter, RigidTransformOfAMatrixPoseKeepsRotationAndTranslation) {
  constexpr float kFloatTolerance = 1e-5f;
  std::mt19937 generator(17);
  for (int trial = 0; trial < 20; ++trial) {
    Eigen::Matrix4d pose = Eigen::Matrix4d::Identity();
    pose.topLeftCorner<3, 3>() = RotationConverter::ToMatrix(RandomQuaternion(&generator));
    pose.topRightCorner<3, 1>() = Eigen::Vector3d(0.5 * trial, -1.0, 2.0);
    const domain::geometry::RigidTransform rigid = RotationConverter::ToRigidTransform(pose);
    EXPECT_TRUE(rigid.IsValid());
    EXPECT_GE(rigid.rotation()(0), 0.0f);
    EXPECT_TRUE(RotationConverter::ToMatrix(rigid).isApprox(pose.cast<float>(), kFloatTolerance));
  }
}

TEST(RotationConverter, MultiplyComposesRotationsInnerFirst) {
  std::mt19937 generator(19);
  for (int trial = 0; trial < 20; ++trial) {
    const Eigen::Vector4f outer = RandomQuaternion(&generator).cast<float>();
    const Eigen::Vector4f inner = RandomQuaternion(&generator).cast<float>();
    const Eigen::Matrix3f product =
        RotationConverter::ToMatrix(RotationConverter::Multiply(outer, inner));
    EXPECT_TRUE(product.isApprox(
        RotationConverter::ToMatrix(outer) * RotationConverter::ToMatrix(inner), 1e-4f));
  }
}

TEST(RotationConverter, NormalizeMapsATinyQuaternionToTheIdentity) {
  EXPECT_EQ(RotationConverter::Normalize(Eigen::Vector4f::Zero()),
            Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f));
  EXPECT_TRUE(RotationConverter::Normalize(Eigen::Vector4f(0.0f, 0.0f, 0.0f, 2.0f))
                  .isApprox(Eigen::Vector4f(0.0f, 0.0f, 0.0f, 1.0f)));
}

TEST(RotationConverter, RotateMatchesTheRotationMatrix) {
  std::mt19937 generator(23);
  const Eigen::Vector3f point(0.3f, -1.2f, 2.0f);
  for (int trial = 0; trial < 20; ++trial) {
    const Eigen::Vector4f rotation =
        RotationConverter::Normalize(RandomQuaternion(&generator).cast<float>());
    EXPECT_TRUE(RotationConverter::Rotate(rotation, point)
                    .isApprox(RotationConverter::ToMatrix(rotation) * point, 1e-4f));
  }
}

TEST(RotationConverter, ToQuaternionOfAHalfTurnKeepsWNonNegative) {
  const Eigen::Matrix3f half_turn = Eigen::Vector3f(-1.0f, -1.0f, 1.0f).asDiagonal();
  const Eigen::Vector4f q = RotationConverter::ToQuaternion(half_turn);
  EXPECT_GE(q(0), 0.0f);
  EXPECT_NEAR(std::abs(q(3)), 1.0f, 1e-6f);
  EXPECT_EQ(RotationConverter::ToQuaternion(Eigen::Matrix3f(Eigen::Matrix3f::Identity())),
            Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f));
}

TEST(RotationConverter, ToQuaternionWithEitherSignKeepsANegativeW) {
  const float angle = 3.5f;
  const Eigen::Matrix3f turn =
      Eigen::AngleAxisf(angle, Eigen::Vector3f::UnitZ()).toRotationMatrix();
  const Eigen::Vector4f q = RotationConverter::ToQuaternionWithEitherSign(turn);
  EXPECT_LT(q(0), 0.0f);
  EXPECT_TRUE(q.isApprox(-RotationConverter::ToQuaternion(turn), 1e-5f));
}

TEST(RotationConverter, ToUnitQuaternionScalesToUnitLengthAndLeavesZeroAtZero) {
  const Eigen::Quaternionf unit =
      RotationConverter::ToUnitQuaternion(Eigen::Vector4f(2.0f, 0.0f, 0.0f, 2.0f));
  EXPECT_NEAR(unit.w(), std::sqrt(0.5f), 1e-6f);
  EXPECT_NEAR(unit.z(), std::sqrt(0.5f), 1e-6f);
  EXPECT_EQ(RotationConverter::ToUnitQuaternion(Eigen::Vector4f::Zero()).coeffs(),
            Eigen::Vector4f::Zero())
      << "unlike Normalize, a zero quaternion is not replaced by the identity";
}

}  // namespace phase::core::geometry
