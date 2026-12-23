#include "core/geometry/spatial_map/depth_scale_field_calculator.h"

#include <gtest/gtest.h>

#include <optional>

namespace phase::core::geometry {

struct DepthScaleFieldScene {
  static constexpr int kWidth_ = 96;
  static constexpr int kHeight_ = 64;
  static constexpr float kWallDepth_ = 2.0f;
};

static domain::frame::PinholeCamera ForwardCamera() {
  domain::frame::PinholeCamera camera;
  camera.set_width(DepthScaleFieldScene::kWidth_);
  camera.set_height(DepthScaleFieldScene::kHeight_);
  camera.set_fx(80.0f);
  camera.set_fy(80.0f);
  camera.set_cx(48.0f);
  camera.set_cy(32.0f);
  return camera;
}

static Eigen::MatrixXf PointsOnWall(const domain::frame::PinholeCamera& camera, int step,
                                    float depth) {
  Eigen::MatrixXf points(
      (DepthScaleFieldScene::kHeight_ / step) * (DepthScaleFieldScene::kWidth_ / step), 3);
  Eigen::Index row = 0;
  for (int pixel_row = step / 2; pixel_row < DepthScaleFieldScene::kHeight_; pixel_row += step) {
    for (int pixel_column = step / 2; pixel_column < DepthScaleFieldScene::kWidth_;
         pixel_column += step) {
      points.row(row++) = Eigen::RowVector3f(
          (static_cast<float>(pixel_column) + 0.5f - camera.cx()) / camera.fx() * depth,
          (static_cast<float>(pixel_row) + 0.5f - camera.cy()) / camera.fy() * depth, depth);
    }
  }
  return points.topRows(row);
}

TEST(DepthScaleFieldCalculatorTest, ScalesADepthMapThatIsOffByOneFactorOntoItsPoints) {
  const domain::frame::PinholeCamera camera = ForwardCamera();
  const std::optional<Eigen::MatrixXf> fitted = DepthScaleFieldCalculator::Run(
      Eigen::MatrixXf::Constant(DepthScaleFieldScene::kHeight_, DepthScaleFieldScene::kWidth_,
                                DepthScaleFieldScene::kWallDepth_ / 1.7f),
      camera, PointsOnWall(camera, 8, DepthScaleFieldScene::kWallDepth_));
  ASSERT_TRUE(fitted.has_value());
  EXPECT_NEAR(fitted->minCoeff(), DepthScaleFieldScene::kWallDepth_, 2e-3f);
  EXPECT_NEAR(fitted->maxCoeff(), DepthScaleFieldScene::kWallDepth_, 2e-3f);
}

TEST(DepthScaleFieldCalculatorTest, FollowsAnErrorThatChangesAcrossThePicture) {
  const domain::frame::PinholeCamera camera = ForwardCamera();
  Eigen::MatrixXf depth(DepthScaleFieldScene::kHeight_, DepthScaleFieldScene::kWidth_);
  for (int column = 0; column < DepthScaleFieldScene::kWidth_; ++column) {
    depth.col(column).setConstant(
        DepthScaleFieldScene::kWallDepth_ /
        (0.9f + 0.2f * static_cast<float>(column) / (DepthScaleFieldScene::kWidth_ - 1)));
  }
  const std::optional<Eigen::MatrixXf> fitted = DepthScaleFieldCalculator::Run(
      depth, camera, PointsOnWall(camera, 4, DepthScaleFieldScene::kWallDepth_));
  ASSERT_TRUE(fitted.has_value());
  EXPECT_NEAR((*fitted)(DepthScaleFieldScene::kHeight_ / 2, 4), DepthScaleFieldScene::kWallDepth_,
              0.02f);
  EXPECT_NEAR((*fitted)(DepthScaleFieldScene::kHeight_ / 2, DepthScaleFieldScene::kWidth_ / 2),
              DepthScaleFieldScene::kWallDepth_, 0.02f);
  EXPECT_NEAR((*fitted)(DepthScaleFieldScene::kHeight_ / 2, DepthScaleFieldScene::kWidth_ - 5),
              DepthScaleFieldScene::kWallDepth_, 0.02f);
}

TEST(DepthScaleFieldCalculatorTest, LeavesOutPointsHiddenBehindTheSurface) {
  const domain::frame::PinholeCamera camera = ForwardCamera();
  const Eigen::MatrixXf seen = PointsOnWall(camera, 4, DepthScaleFieldScene::kWallDepth_);
  const Eigen::MatrixXf hidden = PointsOnWall(camera, 16, 2.0f * DepthScaleFieldScene::kWallDepth_);
  Eigen::MatrixXf points(seen.rows() + hidden.rows(), 3);
  points << seen, hidden;
  const std::optional<Eigen::MatrixXf> fitted = DepthScaleFieldCalculator::Run(
      Eigen::MatrixXf::Constant(DepthScaleFieldScene::kHeight_, DepthScaleFieldScene::kWidth_,
                                DepthScaleFieldScene::kWallDepth_),
      camera, points);
  ASSERT_TRUE(fitted.has_value());
  EXPECT_NEAR(fitted->minCoeff(), DepthScaleFieldScene::kWallDepth_, 0.02f);
  EXPECT_NEAR(fitted->maxCoeff(), DepthScaleFieldScene::kWallDepth_, 0.02f);
}

TEST(DepthScaleFieldCalculatorTest, GivesNothingWhenTooFewPointsAreVisible) {
  const domain::frame::PinholeCamera camera = ForwardCamera();
  const Eigen::MatrixXf points = PointsOnWall(camera, 16, DepthScaleFieldScene::kWallDepth_);
  ASSERT_LT(static_cast<std::size_t>(points.rows()), DepthScaleFieldCalculator::kMinAnchorCount_);
  EXPECT_FALSE(
      DepthScaleFieldCalculator::Run(
          Eigen::MatrixXf::Constant(DepthScaleFieldScene::kHeight_, DepthScaleFieldScene::kWidth_,
                                    DepthScaleFieldScene::kWallDepth_),
          camera, points)
          .has_value());
}

TEST(DepthScaleFieldCalculatorTest, GivesNothingForACameraOfAnotherSize) {
  const domain::frame::PinholeCamera camera = ForwardCamera();
  EXPECT_FALSE(DepthScaleFieldCalculator::Run(
                   Eigen::MatrixXf::Constant(10, 10, DepthScaleFieldScene::kWallDepth_), camera,
                   PointsOnWall(camera, 4, DepthScaleFieldScene::kWallDepth_))
                   .has_value());
}

}  // namespace phase::core::geometry
