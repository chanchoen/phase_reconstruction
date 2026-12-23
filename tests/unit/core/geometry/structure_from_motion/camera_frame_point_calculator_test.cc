#include "core/geometry/structure_from_motion/camera_frame_point_calculator.h"

#include <gtest/gtest.h>

#include <optional>

namespace phase::core::geometry {

static domain::sfm::SfmReconstruction OneCamera() {
  domain::sfm::SfmReconstruction reconstruction;
  reconstruction.rotations_camera_from_world() = {
      Eigen::AngleAxisd(0.5 * EIGEN_PI, Eigen::Vector3d::UnitZ()).toRotationMatrix()};
  reconstruction.translations_camera_from_world() = Eigen::RowVector3d(0.0, 0.0, 2.0);
  return reconstruction;
}

TEST(CameraFramePointCalculatorTest, MovesTheWorldPointIntoTheCamera) {
  const std::optional<Eigen::Vector3d> in_camera =
      CameraFramePointCalculator::Run(OneCamera(), 0, Eigen::Vector3d(1.0, 0.0, 1.0));

  ASSERT_TRUE(in_camera.has_value());
  EXPECT_TRUE(in_camera->isApprox(Eigen::Vector3d(0.0, 1.0, 3.0), 1e-12));
}

TEST(CameraFramePointCalculatorTest, GivesNothingForAPointBehindTheCamera) {
  EXPECT_FALSE(
      CameraFramePointCalculator::Run(OneCamera(), 0, Eigen::Vector3d(0.0, 0.0, -2.0)).has_value());
}

}  // namespace phase::core::geometry
