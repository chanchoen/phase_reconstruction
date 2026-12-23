#include "domain/geometry/point_cloud.h"

#include <gtest/gtest.h>

#include <limits>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::geometry {

TEST(PointCloudTest, StartsEmptyAndValid) {
  const PointCloud points;
  EXPECT_EQ(points.size(), 0);
  EXPECT_TRUE(points.empty());
  EXPECT_FALSE(points.has_colors());
  EXPECT_FALSE(points.has_normals());
  EXPECT_TRUE(points.IsValid());
}

TEST(PointCloudTest, AttributesAreEmptyOrOneRowPerPosition) {
  PointCloud points;
  points.positions() = Eigen::MatrixXf::Zero(4, 3);
  points.colors().setConstant(4, 3, 200);
  points.normals() = Eigen::MatrixXf::Zero(4, 3);
  EXPECT_EQ(points.size(), 4);
  EXPECT_TRUE(points.has_colors());
  EXPECT_TRUE(points.has_normals());
  EXPECT_TRUE(points.IsValid());

  PointCloud short_colors = points;
  short_colors.colors().conservativeResize(3, 3);
  EXPECT_FALSE(short_colors.IsValid());
  PointCloud wide_normals = points;
  wide_normals.normals() = Eigen::MatrixXf::Zero(4, 4);
  EXPECT_FALSE(wide_normals.IsValid());
}

TEST(PointCloudTest, RejectsFlatOrNonFinitePositions) {
  PointCloud flat;
  flat.positions() = Eigen::MatrixXf::Zero(2, 2);
  EXPECT_FALSE(flat.IsValid());
  PointCloud not_finite;
  not_finite.positions() = Eigen::MatrixXf::Zero(2, 3);
  not_finite.positions()(1, 2) = std::numeric_limits<float>::infinity();
  EXPECT_FALSE(not_finite.IsValid());
  PointCloud not_finite_normal;
  not_finite_normal.positions() = Eigen::MatrixXf::Zero(1, 3);
  not_finite_normal.normals() = Eigen::MatrixXf::Zero(1, 3);
  not_finite_normal.normals()(0, 0) = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(not_finite_normal.IsValid());
}

}  // namespace phase::domain::geometry
