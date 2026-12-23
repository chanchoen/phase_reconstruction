#include "domain/geometry/rigid_transform.h"

#include <gtest/gtest.h>

#include <limits>

namespace phase::domain::geometry {

TEST(RigidTransformTest, IdentityIsTheUnitQuaternionWithZeroTranslation) {
  const RigidTransform identity = RigidTransform::Identity();
  EXPECT_EQ(identity.rotation(), Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f));
  EXPECT_EQ(identity.translation(), Eigen::Vector3f::Zero());
  EXPECT_TRUE(identity.IsValid());
}

TEST(RigidTransformTest, RejectsNonUnitRotationsOutsideTheTolerance) {
  RigidTransform transform;
  transform.rotation() = Eigen::Vector4f(1.0f + 0.5e-3f, 0.0f, 0.0f, 0.0f);
  EXPECT_TRUE(transform.IsValid());
  transform.rotation() = Eigen::Vector4f(1.0f + 2e-3f, 0.0f, 0.0f, 0.0f);
  EXPECT_FALSE(transform.IsValid());
  transform.rotation() = Eigen::Vector4f::Zero();
  EXPECT_FALSE(transform.IsValid());
}

TEST(RigidTransformTest, RejectsNonFiniteValues) {
  RigidTransform transform;
  transform.translation().y() = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(transform.IsValid());
  transform = RigidTransform::Identity();
  transform.rotation()(1) = std::numeric_limits<float>::infinity();
  EXPECT_FALSE(transform.IsValid());
}

}  // namespace phase::domain::geometry
