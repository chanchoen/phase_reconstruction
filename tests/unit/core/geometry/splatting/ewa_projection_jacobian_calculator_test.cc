#include "core/geometry/splatting/ewa_projection_jacobian_calculator.h"

#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/clamped_ray_slope_calculator.h"
#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

static domain::frame::PinholeCamera MakeCamera() {
  domain::frame::PinholeCamera camera;
  camera.set_width(640);
  camera.set_height(480);
  camera.set_fx(500.0f);
  camera.set_fy(520.0f);
  camera.set_cx(300.0f);
  camera.set_cy(250.0f);
  return camera;
}

static Eigen::Vector2d ProjectInDouble(const Eigen::Vector3d& point,
                                       const domain::frame::PinholeCamera& camera) {
  return Eigen::Vector2d(camera.fx() * point.x() / point.z() + camera.cx(),
                         camera.fy() * point.y() / point.z() + camera.cy());
}

TEST(EwaProjectionJacobianCalculator, MatchesFiniteDifferencesInsideFrustum) {
  constexpr float kMargin = 1.3f;
  const domain::frame::PinholeCamera camera = MakeCamera();
  const Eigen::Vector3f point(0.4f, -0.3f, 2.5f);
  const Eigen::Matrix<float, 2, 3> jacobian =
      EwaProjectionJacobianCalculator::Run(point, camera, kMargin);
  constexpr double kStep = 1e-5;
  for (int axis = 0; axis < 3; ++axis) {
    Eigen::Vector3d plus = point.cast<double>();
    plus(axis) += kStep;
    Eigen::Vector3d minus = point.cast<double>();
    minus(axis) -= kStep;
    const Eigen::Vector2d numeric =
        (ProjectInDouble(plus, camera) - ProjectInDouble(minus, camera)) / (2.0 * kStep);
    for (int row = 0; row < 2; ++row) {
      EXPECT_NEAR(jacobian(row, axis), numeric(row), 1e-4 * std::max(1.0, std::abs(numeric(row))))
          << "row " << row << " axis " << axis;
    }
  }
}

TEST(EwaProjectionJacobianCalculator, ClampedSlopeReplacesRaySlope) {
  constexpr float kMargin = 1.3f;
  const domain::frame::PinholeCamera camera = MakeCamera();
  const float depth = 2.0f;
  const Eigen::Vector3f point(6.0f * depth, -5.0f * depth, depth);
  const Eigen::Matrix<float, 2, 3> jacobian =
      EwaProjectionJacobianCalculator::Run(point, camera, kMargin);
  const float slope_x =
      ClampedRaySlopeCalculator::Run(6.0f, camera.cx(), camera.fx(), camera.width(), kMargin)
          .slope();
  const float slope_y =
      ClampedRaySlopeCalculator::Run(-5.0f, camera.cy(), camera.fy(), camera.height(), kMargin)
          .slope();
  EXPECT_FLOAT_EQ(jacobian(0, 0), camera.fx() / depth);
  EXPECT_FLOAT_EQ(jacobian(1, 1), camera.fy() / depth);
  EXPECT_EQ(jacobian(0, 1), 0.0f);
  EXPECT_EQ(jacobian(1, 0), 0.0f);
  EXPECT_FLOAT_EQ(jacobian(0, 2), -camera.fx() * slope_x / depth);
  EXPECT_FLOAT_EQ(jacobian(1, 2), -camera.fy() * slope_y / depth);
}

TEST(EwaProjectionJacobianCalculator, IsTheJacobianOfEwaProjection) {
  constexpr float kMargin = 1.3f;
  domain::frame::PinholeCamera camera = MakeCamera();
  camera.rotation_camera_from_world() =
      Eigen::AngleAxisf(0.4f, Eigen::Vector3f(0.3f, 1.0f, -0.2f).normalized()).toRotationMatrix();
  camera.translation_camera_from_world() = Eigen::Vector3f(0.1f, -0.2f, 0.3f);
  Eigen::Matrix3f covariance_world;
  covariance_world << 0.04f, 0.01f, 0.0f, 0.01f, 0.03f, -0.005f, 0.0f, -0.005f, 0.02f;
  for (const auto& slope_x : {0.2f, 3.0f}) {
    const float depth = 3.0f;
    const Eigen::Vector3f point_camera(slope_x * depth, 0.1f * depth, depth);
    const Eigen::Vector3f mean_world = camera.rotation_camera_from_world().transpose() *
                                       (point_camera - camera.translation_camera_from_world());
    const EwaProjection projection =
        EwaProjectionCalculator::Run(mean_world, covariance_world, camera);
    ASSERT_TRUE(projection.is_valid());
    const Eigen::Matrix<float, 2, 3> jacobian_world =
        EwaProjectionJacobianCalculator::Run(camera.rotation_camera_from_world() * mean_world +
                                                 camera.translation_camera_from_world(),
                                             camera, kMargin) *
        camera.rotation_camera_from_world();
    const Eigen::Matrix2f expected =
        jacobian_world * covariance_world * jacobian_world.transpose() +
        EwaProjectionCalculator::kDilation2d_ * Eigen::Matrix2f::Identity();
    EXPECT_TRUE(projection.covariance_pixel().isApprox(expected, 1e-5f)) << "slope " << slope_x;
  }
}

}  // namespace phase::core::geometry
