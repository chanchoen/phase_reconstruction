#include "core/geometry/sampling/oriented_point_calculator_with_depth_back_projection.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <memory>

#include "sparse_point_calculator_test_support.h"

namespace phase::core::geometry {

struct OrientedPointScene {
  static constexpr Eigen::Index kRows_ = 30;
  static constexpr Eigen::Index kColumns_ = 40;
  static constexpr Eigen::Index kInnerPixelCount_ = (kRows_ - 2) * (kColumns_ - 2);
  static constexpr float kDepth_ = 2.0f;
  static constexpr float kPixelCell_ = 1e-3f;
};

TEST(OrientedPointCalculatorWithDepthBackProjection, PutsKeptPixelsOnTheirRaysFacingTheCamera) {
  const test_support::SamplingView view = test_support::MakeView();
  const Eigen::MatrixXf depth = Eigen::MatrixXf::Constant(
      OrientedPointScene::kRows_, OrientedPointScene::kColumns_, OrientedPointScene::kDepth_);
  const std::shared_ptr<domain::geometry::PointCloud> points =
      OrientedPointCalculatorWithDepthBackProjection::Run(view.camera, view.target, depth, depth,
                                                          OrientedPointScene::kPixelCell_);
  ASSERT_NE(points, nullptr);
  ASSERT_EQ(points->positions().rows(), OrientedPointScene::kInnerPixelCount_);
  ASSERT_EQ(points->normals().rows(), OrientedPointScene::kInnerPixelCount_);
  ASSERT_EQ(points->colors().rows(), OrientedPointScene::kInnerPixelCount_);
  const Eigen::Vector3f camera = test_support::ToCamera(view.camera.rotation_camera_from_world(),
                                                        view.camera.translation_camera_from_world(),
                                                        points->positions().row(0).transpose());
  EXPECT_NEAR(camera.z(), OrientedPointScene::kDepth_, 1e-5f);
  EXPECT_NEAR(50.0f * camera.x() / camera.z() + 20.0f, 1.5f, 1e-3f);
  EXPECT_NEAR(50.0f * camera.y() / camera.z() + 15.0f, 1.5f, 1e-3f);
  EXPECT_EQ(points->colors()(0, 0), static_cast<std::uint8_t>(std::lround(1.0f / 40.0f * 255.0f)));
  EXPECT_EQ(points->colors()(0, 2), 128);
  for (Eigen::Index row = 0; row < points->normals().rows(); ++row) {
    EXPECT_NEAR(points->normals()(row, 0), 0.0f, 1e-4f);
    EXPECT_NEAR(points->normals()(row, 1), 0.0f, 1e-4f);
    EXPECT_NEAR(points->normals()(row, 2), -1.0f, 1e-4f);
  }
}

TEST(OrientedPointCalculatorWithDepthBackProjection, ASlantedSurfaceGetsItsOwnNormal) {
  const test_support::SamplingView view = test_support::MakeView();
  const float slope = 0.5f;
  Eigen::MatrixXf depth(OrientedPointScene::kRows_, OrientedPointScene::kColumns_);
  for (Eigen::Index column = 0; column < depth.cols(); ++column) {
    const float ray_x = (static_cast<float>(column) + 0.5f - view.camera.cx()) / view.camera.fx();
    depth.col(column).setConstant(OrientedPointScene::kDepth_ / (1.0f - slope * ray_x));
  }
  const std::shared_ptr<domain::geometry::PointCloud> points =
      OrientedPointCalculatorWithDepthBackProjection::Run(view.camera, view.target, depth, depth,
                                                          OrientedPointScene::kPixelCell_);
  ASSERT_NE(points, nullptr);
  ASSERT_GT(points->normals().rows(), 0);
  const Eigen::Vector3f expected = view.camera.rotation_camera_from_world().transpose() *
                                   Eigen::Vector3f(slope, 0.0f, -1.0f).normalized();
  for (Eigen::Index row = 0; row < points->normals().rows(); ++row) {
    EXPECT_NEAR((points->normals().row(row).transpose() - expected).norm(), 0.0f, 1e-3f);
  }
}

TEST(OrientedPointCalculatorWithDepthBackProjection, KeepsOnePointPerCell) {
  const test_support::SamplingView view = test_support::MakeView();
  const Eigen::MatrixXf depth = Eigen::MatrixXf::Constant(
      OrientedPointScene::kRows_, OrientedPointScene::kColumns_, OrientedPointScene::kDepth_);
  const Eigen::Index coarse = OrientedPointCalculatorWithDepthBackProjection::Run(
                                  view.camera, view.target, depth, depth, 0.5f)
                                  ->positions()
                                  .rows();
  EXPECT_GT(coarse, 1);
  EXPECT_LT(coarse, OrientedPointScene::kInnerPixelCount_ / 4);
  EXPECT_EQ(OrientedPointCalculatorWithDepthBackProjection::Run(view.camera, view.target, depth,
                                                                depth, 10.0f)
                ->positions()
                .rows(),
            1);
}

TEST(OrientedPointCalculatorWithDepthBackProjection, SkipsPixelsNotKeptOrWithoutDepthAround) {
  const test_support::SamplingView view = test_support::MakeView();
  Eigen::MatrixXf depth = Eigen::MatrixXf::Constant(
      OrientedPointScene::kRows_, OrientedPointScene::kColumns_, OrientedPointScene::kDepth_);
  Eigen::MatrixXf kept_depth = depth;
  kept_depth(5, 5) = 0.0f;
  depth(10, 10) = 0.0f;
  kept_depth(10, 10) = 0.0f;
  EXPECT_EQ(OrientedPointCalculatorWithDepthBackProjection::Run(
                view.camera, view.target, depth, kept_depth, OrientedPointScene::kPixelCell_)
                ->positions()
                .rows(),
            OrientedPointScene::kInnerPixelCount_ - 1 - 5);
}

TEST(OrientedPointCalculatorWithDepthBackProjection, RejectsBadInput) {
  const test_support::SamplingView view = test_support::MakeView();
  const Eigen::MatrixXf depth = Eigen::MatrixXf::Constant(
      OrientedPointScene::kRows_, OrientedPointScene::kColumns_, OrientedPointScene::kDepth_);
  const Eigen::MatrixXf other_size = Eigen::MatrixXf::Constant(9, 16, 1.0f);
  EXPECT_EQ(OrientedPointCalculatorWithDepthBackProjection::Run(
                view.camera, view.target, Eigen::MatrixXf(), Eigen::MatrixXf(), 0.1f),
            nullptr);
  EXPECT_EQ(OrientedPointCalculatorWithDepthBackProjection::Run(view.camera, view.target,
                                                                other_size, other_size, 0.1f),
            nullptr);
  EXPECT_EQ(OrientedPointCalculatorWithDepthBackProjection::Run(view.camera, view.target, depth,
                                                                other_size, 0.1f),
            nullptr);
  EXPECT_EQ(OrientedPointCalculatorWithDepthBackProjection::Run(view.camera, view.target, depth,
                                                                depth, 0.0f),
            nullptr);
}

}  // namespace phase::core::geometry
