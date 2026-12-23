#include "core/geometry/sampling/sparse_point_calculator_with_depth_back_projection.h"

#include <gtest/gtest.h>

#include <cmath>

#include "sparse_point_calculator_test_support.h"

namespace phase::core::geometry {

TEST(SparsePointCalculatorWithDepthBackProjection, PutsEachDepthPixelOnItsRayAtItsDepth) {
  const test_support::SamplingView view = test_support::MakeView();
  Eigen::MatrixXf depth = Eigen::MatrixXf::Constant(6, 8, 2.0f);
  depth(0, 0) = 0.0f;
  depth(0, 1) = 9.0f;
  SparsePointSamplingOptions options;
  options.set_points_per_view(48);
  options.set_max_depth(6.0f);
  const domain::geometry::PointCloud points =
      *SparsePointCalculatorWithDepthBackProjection::Run(view.camera, view.target, depth, options);
  ASSERT_EQ(points.positions().rows(), 46);
  const Eigen::Vector3f camera = test_support::ToCamera(view.camera.rotation_camera_from_world(),
                                                        view.camera.translation_camera_from_world(),
                                                        points.positions().row(0).transpose());
  EXPECT_NEAR(camera.z(), 2.0f, 1e-5f);
  EXPECT_NEAR(50.0f * camera.x() / camera.z() + 20.0f, 12.5f, 1e-3f);
  EXPECT_NEAR(50.0f * camera.y() / camera.z() + 15.0f, 2.5f, 1e-3f);
  EXPECT_EQ(points.colors()(0, 0), static_cast<std::uint8_t>(std::lround(12.0f / 40.0f * 255.0f)));
  EXPECT_EQ(points.colors()(0, 1), static_cast<std::uint8_t>(std::lround(2.0f / 30.0f * 255.0f)));
  EXPECT_EQ(points.colors()(0, 2), 128);
}

TEST(SparsePointCalculatorWithDepthBackProjection, SubsamplesOnAGrid) {
  const test_support::SamplingView view = test_support::MakeView();
  const Eigen::MatrixXf depth = Eigen::MatrixXf::Constant(30, 40, 1.0f);
  SparsePointSamplingOptions options;
  options.set_points_per_view(300);
  EXPECT_EQ(
      SparsePointCalculatorWithDepthBackProjection::Run(view.camera, view.target, depth, options)
          ->positions()
          .rows(),
      300);
  options.set_points_per_view(1);
  EXPECT_EQ(
      SparsePointCalculatorWithDepthBackProjection::Run(view.camera, view.target, depth, options)
          ->positions()
          .rows(),
      2);
}

TEST(SparsePointCalculatorWithDepthBackProjection, RejectsBadInput) {
  const test_support::SamplingView view = test_support::MakeView();
  SparsePointSamplingOptions options;
  EXPECT_EQ(SparsePointCalculatorWithDepthBackProjection::Run(view.camera, view.target,
                                                              Eigen::MatrixXf(), options),
            nullptr);
  EXPECT_EQ(SparsePointCalculatorWithDepthBackProjection::Run(
                view.camera, view.target, Eigen::MatrixXf::Constant(9, 16, 1.0f), options),
            nullptr);
  options.set_max_depth(options.min_depth());
  EXPECT_EQ(SparsePointCalculatorWithDepthBackProjection::Run(
                view.camera, view.target, Eigen::MatrixXf::Constant(6, 8, 1.0f), options),
            nullptr);
}

}  // namespace phase::core::geometry
