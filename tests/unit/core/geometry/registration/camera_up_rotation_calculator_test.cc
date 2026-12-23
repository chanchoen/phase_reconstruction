#include "core/geometry/registration/camera_up_rotation_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <optional>
#include <vector>

namespace phase::core::geometry {

static std::vector<Eigen::Matrix3d> Ring(double pitch, double yaw_spread, int count = 12) {
  std::vector<Eigen::Matrix3d> rotations;
  for (int index = 0; index < count; ++index) {
    const double yaw = yaw_spread * 2.0 * std::numbers::pi * index / count;
    const Eigen::Vector3d level(std::cos(yaw), std::sin(yaw), 0.0);
    const Eigen::Vector3d forward =
        (std::cos(pitch) * level - std::sin(pitch) * Eigen::Vector3d::UnitZ()).normalized();
    const Eigen::Vector3d right = forward.cross(Eigen::Vector3d::UnitZ()).normalized();
    const Eigen::Vector3d down = forward.cross(right);
    Eigen::Matrix3d world_from_camera;
    world_from_camera.col(0) = right;
    world_from_camera.col(1) = down;
    world_from_camera.col(2) = forward;
    rotations.push_back(world_from_camera.transpose());
  }
  return rotations;
}

static std::vector<Eigen::Matrix3d> Turned(const std::vector<Eigen::Matrix3d>& rotations,
                                           const Eigen::Matrix3d& world_turn) {
  std::vector<Eigen::Matrix3d> turned;
  for (const auto& rotation : rotations) {
    turned.push_back(rotation * world_turn.transpose());
  }
  return turned;
}

static Eigen::Matrix3d SomeTurn() {
  return (Eigen::AngleAxisd(2.2, Eigen::Vector3d(0.3, -0.8, 0.5).normalized())).toRotationMatrix();
}

TEST(CameraUpRotationCalculatorTest, AnUprightWorldIsLeftAlone) {
  EXPECT_FALSE(CameraUpRotationCalculator::Run(Ring(0.3, 1.0)).has_value());
}

TEST(CameraUpRotationCalculatorTest, NoCamerasGiveNothing) {
  EXPECT_FALSE(CameraUpRotationCalculator::Run({}).has_value());
}

TEST(CameraUpRotationCalculatorTest, ATurnedWorldComesBackUpright) {
  const Eigen::Matrix3d turn = SomeTurn();
  const std::optional<CameraUpRotation> up =
      CameraUpRotationCalculator::Run(Turned(Ring(0.4, 1.0), turn));
  ASSERT_TRUE(up.has_value());
  EXPECT_LT(
      (up->aligned_from_solved() * (turn * Eigen::Vector3d::UnitZ()) - Eigen::Vector3d::UnitZ())
          .norm(),
      1e-6);
  EXPECT_GT(up->angle_degrees(), 1.0);
}

TEST(CameraUpRotationCalculatorTest, AnUpsideDownWorldTurnsHalfway) {
  const Eigen::Matrix3d flip = Eigen::Vector3d(1.0, -1.0, -1.0).asDiagonal();
  const std::optional<CameraUpRotation> up =
      CameraUpRotationCalculator::Run(Turned(Ring(0.2, 1.0), flip));
  ASSERT_TRUE(up.has_value());
  EXPECT_NEAR(up->angle_degrees(), 180.0, 1e-6);
  EXPECT_LT(
      (up->aligned_from_solved() * (flip * Eigen::Vector3d::UnitZ()) - Eigen::Vector3d::UnitZ())
          .norm(),
      1e-6);
}

TEST(CameraUpRotationCalculatorTest, PitchedCamerasThatNeverTurnStillFindUp) {
  const Eigen::Matrix3d turn = SomeTurn();
  const std::optional<CameraUpRotation> up =
      CameraUpRotationCalculator::Run(Turned(Ring(0.61, 0.0, 8), turn));
  ASSERT_TRUE(up.has_value());
  const Eigen::Vector3d found = up->aligned_from_solved() * (turn * Eigen::Vector3d::UnitZ());
  const Eigen::Vector3d right =
      up->aligned_from_solved() * turn * Ring(0.61, 0.0, 1)[0].transpose().col(0);
  EXPECT_NEAR(right.dot(Eigen::Vector3d::UnitZ()), 0.0, 1e-6);
  EXPECT_GT(found.dot(Eigen::Vector3d::UnitZ()), 0.0);
}

TEST(CameraUpRotationCalculatorTest, PitchDoesNotTiltTheUpOfCamerasLookingAround) {
  const Eigen::Matrix3d turn = SomeTurn();
  const std::optional<CameraUpRotation> up =
      CameraUpRotationCalculator::Run(Turned(Ring(0.6, 0.5), turn));
  ASSERT_TRUE(up.has_value());
  EXPECT_LT(
      (up->aligned_from_solved() * (turn * Eigen::Vector3d::UnitZ()) - Eigen::Vector3d::UnitZ())
          .norm(),
      1e-6);
}

}  // namespace phase::core::geometry
