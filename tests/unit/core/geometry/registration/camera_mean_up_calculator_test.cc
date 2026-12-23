#include "core/geometry/registration/camera_mean_up_calculator.h"

#include <gtest/gtest.h>

#include <optional>
#include <vector>

namespace phase::core::geometry {

static Eigen::Matrix3d WorldFromCamera(const Eigen::Vector3d& down) {
  Eigen::Matrix3d world_from_camera = Eigen::Matrix3d::Identity();
  world_from_camera.col(1) = down;
  return world_from_camera;
}

TEST(CameraMeanUpCalculatorTest, SumsTheNegatedCameraDownAxes) {
  const std::vector<Eigen::Matrix3d> rotations = {WorldFromCamera(Eigen::Vector3d(0.0, 0.0, -1.0)),
                                                  WorldFromCamera(Eigen::Vector3d(1.0, 0.0, 0.0))};

  EXPECT_EQ(CameraMeanUpCalculator::CalculateSum(rotations), Eigen::Vector3d(-1.0, 0.0, 1.0));
}

TEST(CameraMeanUpCalculatorTest, AveragesTheUpOfEveryCamera) {
  const std::vector<Eigen::Matrix3d> rotations = {WorldFromCamera(Eigen::Vector3d(0.0, 0.0, -1.0)),
                                                  WorldFromCamera(Eigen::Vector3d(0.0, 0.0, -1.0)),
                                                  WorldFromCamera(Eigen::Vector3d(0.0, -1.0, 0.0)),
                                                  WorldFromCamera(Eigen::Vector3d(0.0, 1.0, 0.0))};

  const std::optional<Eigen::Vector3d> mean_up = CameraMeanUpCalculator::Run(rotations);

  ASSERT_TRUE(mean_up.has_value());
  EXPECT_EQ(*mean_up, Eigen::Vector3d(0.0, 0.0, 0.5));
}

TEST(CameraMeanUpCalculatorTest, HasNoMeanWithoutCameras) {
  EXPECT_FALSE(CameraMeanUpCalculator::Run({}).has_value());
  EXPECT_EQ(CameraMeanUpCalculator::CalculateSum({}), Eigen::Vector3d::Zero());
}

}  // namespace phase::core::geometry
