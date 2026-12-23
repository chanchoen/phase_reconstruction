#include "core/geometry/subset_selection/covisible_neighbor_view_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include "core/geometry/subset_selection/neighbor_view_calculator.h"

namespace phase::core::geometry {

static domain::frame::PinholeCamera CameraAt(float x) {
  domain::frame::PinholeCamera camera;
  camera.set_width(64);
  camera.set_height(48);
  camera.set_fx(64.0f);
  camera.set_fy(64.0f);
  camera.translation_camera_from_world() = Eigen::Vector3f(-x, 0.0f, 0.0f);
  return camera;
}

static Eigen::MatrixXf WallPoints(Eigen::Index count) {
  Eigen::MatrixXf points(count, 3);
  for (Eigen::Index row = 0; row < count; ++row) {
    points.row(row) << 0.05f * static_cast<float>(row), 0.0f, 3.0f;
  }
  return points;
}

static std::vector<Eigen::Index> AllRows(Eigen::Index count) {
  std::vector<Eigen::Index> rows;
  for (Eigen::Index row = 0; row < count; ++row) {
    rows.push_back(row);
  }
  return rows;
}

TEST(CovisibleNeighborViewCalculatorTest, PrefersAViewThatSeesTheSamePointsFromFartherAway) {
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.05f),
                                                             CameraAt(1.0f)};
  const std::vector<std::vector<Eigen::Index>> rows(3, AllRows(30));
  const std::vector<std::vector<std::size_t>> neighbors =
      CovisibleNeighborViewCalculator::Run(cameras, WallPoints(30), rows, 1);
  ASSERT_EQ(neighbors.size(), 3u);
  EXPECT_EQ(neighbors[0], (std::vector<std::size_t>{2}));
}

TEST(CovisibleNeighborViewCalculatorTest, PrefersTheWidestParallaxAmongWellSharedViews) {
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.6f),
                                                             CameraAt(1.5f)};
  const std::vector<std::vector<Eigen::Index>> rows(3, AllRows(30));
  EXPECT_EQ(CovisibleNeighborViewCalculator::Run(cameras, WallPoints(30), rows, 1)[0],
            (std::vector<std::size_t>{2}));
}

TEST(CovisibleNeighborViewCalculatorTest, FillsFromTheNearestViewsWhenTooFewPointsAreShared) {
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.05f),
                                                             CameraAt(1.0f)};
  const std::vector<std::vector<Eigen::Index>> rows(3, AllRows(10));
  EXPECT_EQ(CovisibleNeighborViewCalculator::Run(cameras, WallPoints(10), rows, 1),
            NeighborViewCalculator::Run(cameras, 1));
}

TEST(CovisibleNeighborViewCalculatorTest, GivesTheNearestViewsWithoutObservationsForEveryView) {
  const std::vector<domain::frame::PinholeCamera> cameras = {CameraAt(0.0f), CameraAt(0.05f),
                                                             CameraAt(1.0f)};
  EXPECT_EQ(CovisibleNeighborViewCalculator::Run(cameras, WallPoints(30), {}, 2),
            NeighborViewCalculator::Run(cameras, 2));
}

}  // namespace phase::core::geometry
