#include "domain/geometry/mesh.h"

#include <gtest/gtest.h>

#include <limits>

namespace phase::domain::geometry {

static Mesh Triangle() {
  Mesh mesh;
  mesh.points().resize(3, 3);
  mesh.points() << 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f;
  mesh.indices() = {0, 1, 2};
  return mesh;
}

TEST(MeshTest, EmptyMeshAndPointSetAreValid) {
  EXPECT_TRUE(Mesh{}.IsValid());
  Mesh points = Triangle();
  points.indices().clear();
  EXPECT_TRUE(points.IsValid());
  EXPECT_TRUE(Triangle().IsValid());
}

TEST(MeshTest, RejectsBrokenTrianglesAndPoints) {
  Mesh partial = Triangle();
  partial.indices().pop_back();
  EXPECT_FALSE(partial.IsValid());
  Mesh out_of_range = Triangle();
  out_of_range.indices()[2] = 3;
  EXPECT_FALSE(out_of_range.IsValid());
  Mesh flat = Triangle();
  flat.points().conservativeResize(3, 2);
  EXPECT_FALSE(flat.IsValid());
  Mesh not_finite = Triangle();
  not_finite.points()(1, 1) = std::numeric_limits<float>::infinity();
  EXPECT_FALSE(not_finite.IsValid());
}

TEST(MeshTest, VertexAttributesAreEmptyOrOneRowPerPoint) {
  Mesh mesh = Triangle();
  EXPECT_FALSE(mesh.has_normals());
  mesh.normals() = Eigen::MatrixXf::Zero(3, 3);
  mesh.colors().setConstant(3, 3, 128);
  mesh.texture_coordinates() = Eigen::MatrixXf::Zero(3, 2);
  EXPECT_TRUE(mesh.has_normals() && mesh.has_colors() && mesh.has_texture_coordinates());
  EXPECT_TRUE(mesh.IsValid());

  Mesh short_normals = mesh;
  short_normals.normals().conservativeResize(2, 3);
  EXPECT_FALSE(short_normals.IsValid());
  Mesh short_colors = mesh;
  short_colors.colors().conservativeResize(2, 3);
  EXPECT_FALSE(short_colors.IsValid());
  Mesh wide_coordinates = mesh;
  wide_coordinates.texture_coordinates() = Eigen::MatrixXf::Zero(3, 3);
  EXPECT_FALSE(wide_coordinates.IsValid());
  Mesh not_finite_normal = mesh;
  not_finite_normal.normals()(0, 0) = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(not_finite_normal.IsValid());
}

}  // namespace phase::domain::geometry
