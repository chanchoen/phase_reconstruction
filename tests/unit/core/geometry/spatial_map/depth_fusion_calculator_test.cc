#include "core/geometry/spatial_map/depth_fusion_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <vector>

namespace phase::core::geometry {

struct DepthFusionScene {
  static constexpr int kWidth_ = 64;
  static constexpr int kHeight_ = 48;
  static constexpr float kWallDepth_ = 2.0f;
  static constexpr float kTolerance_ = 1e-4f;
};

static domain::frame::PinholeCamera CameraAt(float x) {
  domain::frame::PinholeCamera camera;
  camera.set_width(DepthFusionScene::kWidth_);
  camera.set_height(DepthFusionScene::kHeight_);
  camera.set_fx(64.0f);
  camera.set_fy(64.0f);
  camera.set_cx(32.0f);
  camera.set_cy(24.0f);
  camera.translation_camera_from_world() = Eigen::Vector3f(-x, 0.0f, 0.0f);
  return camera;
}

static std::vector<Eigen::MatrixXf> WallDepths(std::size_t view_count) {
  return std::vector<Eigen::MatrixXf>(
      view_count, Eigen::MatrixXf::Constant(DepthFusionScene::kHeight_, DepthFusionScene::kWidth_,
                                            DepthFusionScene::kWallDepth_));
}

static Eigen::MatrixXf PointAtDepth(float depth) {
  Eigen::MatrixXf positions(1, 3);
  positions << 0.0f, 0.0f, depth;
  return positions;
}

static Eigen::MatrixXf Normal(float x, float y, float z) {
  Eigen::MatrixXf normals(1, 3);
  normals << x, y, z;
  return normals;
}

static std::vector<domain::frame::PinholeCamera> Cameras() {
  return {CameraAt(0.0f), CameraAt(0.25f), CameraAt(-0.25f)};
}

static std::vector<std::vector<std::size_t>> Neighbors() {
  return {{1, 2}, {0, 2}, {0, 1}};
}

TEST(DepthFusionCalculatorTest, MovesAPointBehindTheWallOntoTheWallTheNeighborsSee) {
  const std::optional<Eigen::MatrixXf> fused =
      DepthFusionCalculator::Run(PointAtDepth(2.1f), Normal(0.0f, 0.0f, 1.0f),
                                 Eigen::VectorXi::Zero(1), WallDepths(3), Cameras(), Neighbors());
  ASSERT_TRUE(fused.has_value());
  ASSERT_EQ(fused->rows(), 1);
  EXPECT_NEAR((*fused)(0, 2), DepthFusionScene::kWallDepth_, DepthFusionScene::kTolerance_);
  EXPECT_NEAR((*fused)(0, 0), 0.0f, DepthFusionScene::kTolerance_);
}

TEST(DepthFusionCalculatorTest, KeepsAPointFartherFromTheNeighborSurfacesThanTheRelativeLimit) {
  const std::optional<Eigen::MatrixXf> fused =
      DepthFusionCalculator::Run(PointAtDepth(2.5f), Normal(0.0f, 0.0f, 1.0f),
                                 Eigen::VectorXi::Zero(1), WallDepths(3), Cameras(), Neighbors());
  ASSERT_TRUE(fused.has_value());
  EXPECT_NEAR((*fused)(0, 2), 2.5f, DepthFusionScene::kTolerance_);
}

TEST(DepthFusionCalculatorTest, IgnoresNeighborsWhoseRaysGrazeTheSurface) {
  const std::optional<Eigen::MatrixXf> fused =
      DepthFusionCalculator::Run(PointAtDepth(2.1f), Normal(1.0f, 0.0f, 0.0f),
                                 Eigen::VectorXi::Zero(1), WallDepths(3), Cameras(), Neighbors());
  ASSERT_TRUE(fused.has_value());
  EXPECT_NEAR((*fused)(0, 0), 0.0f, DepthFusionScene::kTolerance_);
  EXPECT_NEAR((*fused)(0, 2), 2.1f, DepthFusionScene::kTolerance_);
}

TEST(DepthFusionCalculatorTest, TheViewThePointCameFromIsNotItsOwnNeighbor) {
  const std::optional<Eigen::MatrixXf> fused =
      DepthFusionCalculator::Run(PointAtDepth(2.1f), Normal(0.0f, 0.0f, 1.0f),
                                 Eigen::VectorXi::Zero(1), WallDepths(3), Cameras(), {{0}, {}, {}});
  ASSERT_TRUE(fused.has_value());
  EXPECT_NEAR((*fused)(0, 2), 2.1f, DepthFusionScene::kTolerance_);
}

TEST(DepthFusionCalculatorTest, GivesNothingWhenThePointRowsDoNotMatch) {
  EXPECT_FALSE(DepthFusionCalculator::Run(PointAtDepth(2.1f), Eigen::MatrixXf(2, 3),
                                          Eigen::VectorXi::Zero(1), WallDepths(3), Cameras(),
                                          Neighbors())
                   .has_value());
  EXPECT_FALSE(DepthFusionCalculator::Run(PointAtDepth(2.1f), Normal(0.0f, 0.0f, 1.0f),
                                          Eigen::VectorXi::Constant(1, 3), WallDepths(3), Cameras(),
                                          Neighbors())
                   .has_value());
}

}  // namespace phase::core::geometry
