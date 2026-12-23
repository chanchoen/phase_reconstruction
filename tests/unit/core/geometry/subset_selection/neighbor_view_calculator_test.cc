#include "core/geometry/subset_selection/neighbor_view_calculator.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::core::geometry {

static domain::frame::PinholeCamera CameraAt(float x, bool is_turned_back) {
  domain::frame::PinholeCamera camera;
  camera.set_width(64);
  camera.set_height(48);
  camera.set_fx(64.0f);
  camera.set_fy(64.0f);
  if (is_turned_back) {
    camera.rotation_camera_from_world() =
        Eigen::AngleAxisf(static_cast<float>(EIGEN_PI), Eigen::Vector3f::UnitY())
            .toRotationMatrix();
  }
  camera.translation_camera_from_world() =
      -(camera.rotation_camera_from_world() * Eigen::Vector3f(x, 0.0f, 0.0f));
  return camera;
}

TEST(NeighborViewCalculatorTest, TakesTheNearestViewsThatLookTheSameWay) {
  const std::vector<domain::frame::PinholeCamera> cameras = {
      CameraAt(0.0f, false), CameraAt(1.0f, false), CameraAt(2.0f, false), CameraAt(5.0f, false)};
  const std::vector<std::vector<std::size_t>> neighbors = NeighborViewCalculator::Run(cameras, 2);
  ASSERT_EQ(neighbors.size(), 4u);
  EXPECT_EQ(neighbors[0], (std::vector<std::size_t>{1, 2}));
  EXPECT_EQ(neighbors[3], (std::vector<std::size_t>{2, 1}));
}

TEST(NeighborViewCalculatorTest, PutsAViewTurnedAwayBehindAFartherOneLookingTheSameWay) {
  const std::vector<domain::frame::PinholeCamera> cameras = {
      CameraAt(0.0f, false), CameraAt(0.1f, true), CameraAt(1.0f, false), CameraAt(2.0f, false)};
  EXPECT_EQ(NeighborViewCalculator::Run(cameras, 1)[0], (std::vector<std::size_t>{2}));
}

TEST(NeighborViewCalculatorTest, GivesEveryOtherViewWhenFewerThanAsked) {
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f, false),
                                                             CameraAt(1.0f, false)};
  const std::vector<std::vector<std::size_t>> neighbors = NeighborViewCalculator::Run(cameras, 4);
  EXPECT_EQ(neighbors[0], (std::vector<std::size_t>{1}));
  EXPECT_EQ(neighbors[1], (std::vector<std::size_t>{0}));
  EXPECT_TRUE(NeighborViewCalculator::Run({}, 4).empty());
}

}  // namespace phase::core::geometry
