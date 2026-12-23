#include "core/geometry/spatial_map/depth_consistency_calculator.h"

#include <gtest/gtest.h>

#include <optional>
#include <vector>

namespace phase::core::geometry {

struct DepthConsistencyScene {
  static constexpr int kWidth_ = 64;
  static constexpr int kHeight_ = 48;
  static constexpr float kWallDepth_ = 2.0f;
};

static domain::frame::PinholeCamera CameraAt(float x) {
  domain::frame::PinholeCamera camera;
  camera.set_width(DepthConsistencyScene::kWidth_);
  camera.set_height(DepthConsistencyScene::kHeight_);
  camera.set_fx(64.0f);
  camera.set_fy(64.0f);
  camera.set_cx(32.0f);
  camera.set_cy(24.0f);
  camera.translation_camera_from_world() = Eigen::Vector3f(-x, 0.0f, 0.0f);
  return camera;
}

TEST(DepthConsistencyCalculatorTest, CountsTheNeighborsThatSeeTheSameSurface) {
  const std::vector<Eigen::MatrixXf> depths(
      3, Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                   DepthConsistencyScene::kWallDepth_));
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.25f),
                                                             CameraAt(-0.25f)};
  const std::optional<DepthAgreement> agreement =
      DepthConsistencyCalculator::Run(depths, cameras, 0, {1, 2});
  ASSERT_TRUE(agreement.has_value());
  const Eigen::MatrixXi& count = agreement->agreement_counts();
  ASSERT_EQ(count.rows(), DepthConsistencyScene::kHeight_);
  ASSERT_EQ(count.cols(), DepthConsistencyScene::kWidth_);
  EXPECT_EQ(count(DepthConsistencyScene::kHeight_ / 2, DepthConsistencyScene::kWidth_ / 2), 2);
  EXPECT_EQ(count(DepthConsistencyScene::kHeight_ / 2, 0), 1);
  EXPECT_EQ(count(DepthConsistencyScene::kHeight_ / 2, DepthConsistencyScene::kWidth_ - 1), 1);
  EXPECT_EQ(agreement->conflict_counts().maxCoeff(), 0);
}

TEST(DepthConsistencyCalculatorTest, CountsANeighborThatSeesPastThePointAsAConflict) {
  const std::vector<Eigen::MatrixXf> depths = {
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                DepthConsistencyScene::kWallDepth_),
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                1.1f * DepthConsistencyScene::kWallDepth_)};
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.25f)};
  const std::optional<DepthAgreement> agreement =
      DepthConsistencyCalculator::Run(depths, cameras, 0, {1});
  ASSERT_TRUE(agreement.has_value());
  EXPECT_EQ(agreement->agreement_counts().maxCoeff(), 0);
  EXPECT_EQ(agreement->conflict_counts()(DepthConsistencyScene::kHeight_ / 2,
                                         DepthConsistencyScene::kWidth_ / 2),
            1);
}

TEST(DepthConsistencyCalculatorTest, ANeighborThatSeesSomethingNearerNeitherAgreesNorConflicts) {
  const std::vector<Eigen::MatrixXf> depths = {
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                DepthConsistencyScene::kWallDepth_),
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                0.9f * DepthConsistencyScene::kWallDepth_)};
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.25f)};
  const std::optional<DepthAgreement> agreement =
      DepthConsistencyCalculator::Run(depths, cameras, 0, {1});
  ASSERT_TRUE(agreement.has_value());
  EXPECT_EQ(agreement->agreement_counts().maxCoeff(), 0);
  EXPECT_EQ(agreement->conflict_counts().maxCoeff(), 0);
}

TEST(DepthConsistencyCalculatorTest, SkipsPixelsAndNeighborsWithoutDepth) {
  std::vector<Eigen::MatrixXf> depths = {
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                DepthConsistencyScene::kWallDepth_),
      Eigen::MatrixXf(),
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                DepthConsistencyScene::kWallDepth_)};
  depths[0](DepthConsistencyScene::kHeight_ / 2, DepthConsistencyScene::kWidth_ / 2) = 0.0f;
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.25f),
                                                             CameraAt(-0.25f)};
  const std::optional<DepthAgreement> agreement =
      DepthConsistencyCalculator::Run(depths, cameras, 0, {1, 2});
  ASSERT_TRUE(agreement.has_value());
  const Eigen::MatrixXi& count = agreement->agreement_counts();
  EXPECT_EQ(count(DepthConsistencyScene::kHeight_ / 2, DepthConsistencyScene::kWidth_ / 2), 0);
  EXPECT_EQ(count(DepthConsistencyScene::kHeight_ / 2, DepthConsistencyScene::kWidth_ / 2 + 1), 1);
}

TEST(DepthConsistencyCalculatorTest, GivesNothingForAViewWithoutDepth) {
  const std::vector<Eigen::MatrixXf> depths = {
      Eigen::MatrixXf(),
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                DepthConsistencyScene::kWallDepth_)};
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.25f)};
  EXPECT_FALSE(DepthConsistencyCalculator::Run(depths, cameras, 0, {1}).has_value());
}

TEST(DepthConsistencyCalculatorTest, CountsANeighborSurfaceInFrontOfThePointAsAnOcclusion) {
  const std::vector<Eigen::MatrixXf> depths = {
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                DepthConsistencyScene::kWallDepth_),
      Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                0.9f * DepthConsistencyScene::kWallDepth_)};
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.25f)};
  const std::optional<DepthAgreement> agreement =
      DepthConsistencyCalculator::Run(depths, cameras, 0, {1});
  ASSERT_TRUE(agreement.has_value());
  EXPECT_EQ(agreement->occlusion_counts()(DepthConsistencyScene::kHeight_ / 2,
                                          DepthConsistencyScene::kWidth_ / 2),
            1);
}

TEST(DepthConsistencyCalculatorTest, ANeighborSeeingTheSameSurfaceDoesNotOcclude) {
  const std::vector<Eigen::MatrixXf> depths(
      2, Eigen::MatrixXf::Constant(DepthConsistencyScene::kHeight_, DepthConsistencyScene::kWidth_,
                                   DepthConsistencyScene::kWallDepth_));
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.25f)};
  const std::optional<DepthAgreement> agreement =
      DepthConsistencyCalculator::Run(depths, cameras, 0, {1});
  ASSERT_TRUE(agreement.has_value());
  EXPECT_EQ(agreement->occlusion_counts().maxCoeff(), 0);
}

}  // namespace phase::core::geometry
