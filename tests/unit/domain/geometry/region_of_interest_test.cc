#include "domain/geometry/region_of_interest.h"

#include <gtest/gtest.h>

#include <cmath>

namespace phase::domain::geometry {

TEST(RegionOfInterestTest, StartsAsAUnitBoxAtTheOriginWithoutRotation) {
  const RegionOfInterest region;
  EXPECT_EQ(region.shape(), RegionOfInterest::Shape::kBox);
  EXPECT_TRUE(region.center().isZero());
  EXPECT_EQ(region.half_extents(), Eigen::Vector3f::Ones());
  EXPECT_FLOAT_EQ(region.radius(), 1.0f);
  EXPECT_EQ(region.rotation(), Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f));
}

TEST(RegionOfInterestTest, KeepsTheFieldsItIsGiven) {
  RegionOfInterest region;
  region.set_shape(RegionOfInterest::Shape::kSphere);
  region.set_center(Eigen::Vector3f(1.0f, 2.0f, 3.0f));
  region.set_half_extents(Eigen::Vector3f(0.5f, 1.5f, 2.5f));
  region.set_radius(4.0f);
  region.set_rotation(Eigen::Vector4f(0.0f, 1.0f, 0.0f, 0.0f));
  EXPECT_EQ(region.shape(), RegionOfInterest::Shape::kSphere);
  EXPECT_EQ(region.center(), Eigen::Vector3f(1.0f, 2.0f, 3.0f));
  EXPECT_EQ(region.half_extents(), Eigen::Vector3f(0.5f, 1.5f, 2.5f));
  EXPECT_FLOAT_EQ(region.radius(), 4.0f);
  EXPECT_EQ(region.rotation(), Eigen::Vector4f(0.0f, 1.0f, 0.0f, 0.0f));
}

TEST(RegionOfInterestTest, EditsTheVectorsInPlace) {
  RegionOfInterest region;
  region.center().y() = 2.0f;
  region.half_extents().z() = 3.0f;
  region.rotation()(0) = 0.5f;
  EXPECT_FLOAT_EQ(region.center().y(), 2.0f);
  EXPECT_FLOAT_EQ(region.half_extents().z(), 3.0f);
  EXPECT_FLOAT_EQ(region.rotation()(0), 0.5f);
}

TEST(RegionOfInterestTest, ContainsPointsOfRotatedBoxesAndSpheres) {
  RegionOfInterest box;
  box.set_center(Eigen::Vector3f(1.0f, 0.0f, 0.0f));
  box.set_half_extents(Eigen::Vector3f(1.0f, 0.5f, 0.25f));
  const float half_sqrt2 = std::sqrt(0.5f);
  box.set_rotation(Eigen::Vector4f(half_sqrt2, 0.0f, 0.0f, half_sqrt2));
  EXPECT_TRUE(box.Contains(Eigen::Vector3f(1.0f, 0.9f, 0.0f)));
  EXPECT_FALSE(box.Contains(Eigen::Vector3f(1.9f, 0.0f, 0.0f)));
  EXPECT_TRUE(box.Contains(Eigen::Vector3f(1.4f, 0.0f, 0.2f)));
  EXPECT_FALSE(box.Contains(Eigen::Vector3f(1.0f, 0.0f, 0.3f)));
  RegionOfInterest sphere;
  sphere.set_shape(RegionOfInterest::Shape::kSphere);
  sphere.set_center(Eigen::Vector3f(0.0f, 0.0f, 2.0f));
  sphere.set_radius(1.0f);
  EXPECT_TRUE(sphere.Contains(Eigen::Vector3f(0.0f, 1.0f, 2.0f)));
  EXPECT_FALSE(sphere.Contains(Eigen::Vector3f(0.0f, 1.01f, 2.0f)));
}

TEST(RegionOfInterestTest, AZeroOrNonFiniteRotationIsTheIdentity) {
  RegionOfInterest region;
  region.set_rotation(Eigen::Vector4f::Zero());
  EXPECT_TRUE(region.RotationMatrix().isIdentity());
  region.set_rotation(Eigen::Vector4f(std::nanf(""), 0.0f, 0.0f, 0.0f));
  EXPECT_TRUE(region.RotationMatrix().isIdentity());
  region.set_rotation(Eigen::Vector4f(2.0f, 0.0f, 0.0f, 0.0f));
  EXPECT_TRUE(region.RotationMatrix().isApprox(Eigen::Matrix3f::Identity()));
}

TEST(RegionOfInterestTest, RejectsNegativeOrNonFiniteSizes) {
  RegionOfInterest region;
  EXPECT_TRUE(region.IsValid());
  region.set_radius(-1.0f);
  EXPECT_FALSE(region.IsValid());
  region.set_radius(1.0f);
  region.set_half_extents(Eigen::Vector3f(1.0f, -0.5f, 1.0f));
  EXPECT_FALSE(region.IsValid());
  region.set_half_extents(Eigen::Vector3f::Ones());
  region.set_center(Eigen::Vector3f(std::nanf(""), 0.0f, 0.0f));
  EXPECT_FALSE(region.IsValid());
}

}  // namespace phase::domain::geometry
