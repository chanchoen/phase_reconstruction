#include "core/geometry/sampling/sparse_point_calculator_with_view_rays.h"

#include <gtest/gtest.h>

#include "sparse_point_calculator_test_support.h"

namespace phase::core::geometry {

TEST(SparsePointCalculatorWithViewRays, SamplesInsideTheFrustumAndDepthRange) {
  const test_support::SamplingView view = test_support::MakeView();
  SparsePointSamplingOptions options;
  options.set_points_per_view(500);
  options.set_min_depth(0.5f);
  options.set_max_depth(3.0f);
  const domain::geometry::PointCloud points =
      *SparsePointCalculatorWithViewRays::Run(view.camera, view.target, 7, options);
  const Eigen::MatrixXf& positions = points.positions();
  ASSERT_EQ(positions.rows(), 500);
  const Eigen::Matrix3f& rotation_camera_from_world = view.camera.rotation_camera_from_world();
  const Eigen::Vector3f& translation_camera_from_world =
      view.camera.translation_camera_from_world();
  for (Eigen::Index row = 0; row < positions.rows(); ++row) {
    const Eigen::Vector3f camera = test_support::ToCamera(
        rotation_camera_from_world, translation_camera_from_world, positions.row(row).transpose());
    ASSERT_GE(camera.z(), 0.5f - 1e-4f);
    ASSERT_LE(camera.z(), 3.0f + 1e-4f);
    const float u = 50.0f * camera.x() / camera.z() + 20.0f;
    const float v = 50.0f * camera.y() / camera.z() + 15.0f;
    ASSERT_GE(u, -1e-3f);
    ASSERT_LE(u, 40.0f + 1e-3f);
    ASSERT_GE(v, -1e-3f);
    ASSERT_LE(v, 30.0f + 1e-3f);
  }
  EXPECT_EQ(
      SparsePointCalculatorWithViewRays::Run(view.camera, view.target, 7, options)->positions(),
      points.positions());
  EXPECT_NE(
      SparsePointCalculatorWithViewRays::Run(view.camera, view.target, 8, options)->positions(),
      points.positions());
}

TEST(SparsePointCalculatorWithViewRays, RejectsBadOptions) {
  const test_support::SamplingView view = test_support::MakeView();
  SparsePointSamplingOptions options;
  options.set_min_depth(0.0f);
  EXPECT_EQ(SparsePointCalculatorWithViewRays::Run(view.camera, view.target, 1, options), nullptr);
  options = SparsePointSamplingOptions{};
  options.set_points_per_view(0);
  EXPECT_EQ(SparsePointCalculatorWithViewRays::Run(view.camera, view.target, 1, options), nullptr);
}

}  // namespace phase::core::geometry
