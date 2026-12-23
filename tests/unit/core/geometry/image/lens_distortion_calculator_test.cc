#include "core/geometry/image/lens_distortion_calculator.h"

#include <gtest/gtest.h>

#include <cmath>

#include "domain/frame/distorted_camera.h"

namespace phase::core::geometry {

TEST(LensDistortionCalculator, NoneIsTheIdentity) {
  const domain::frame::LensDistortion none;
  const Eigen::Vector2d point(0.3, -0.7);
  EXPECT_EQ(LensDistortionCalculator::Run(none, point), point);
  EXPECT_EQ(LensDistortionCalculator::RadialFactor(none, 4.0), 1.0);
}

TEST(LensDistortionCalculator, RadialTangentialMatchesTheBrownConradyFormula) {
  domain::frame::LensDistortion distortion;
  distortion.set_model(domain::frame::LensDistortionModel::kRadialTangential);
  distortion.set_k1(0.1);
  distortion.set_k2(-0.05);
  distortion.set_k3(0.01);
  distortion.set_k4(0.02);
  distortion.set_k5(0.003);
  distortion.set_k6(-0.001);
  distortion.set_p1(0.002);
  distortion.set_p2(-0.003);
  const double x = 0.4;
  const double y = -0.25;
  const double s = x * x + y * y;
  const double radial = (1.0 + 0.1 * s - 0.05 * s * s + 0.01 * s * s * s) /
                        (1.0 + 0.02 * s + 0.003 * s * s - 0.001 * s * s * s);
  const Eigen::Vector2d expected(x * radial + 2.0 * 0.002 * x * y - 0.003 * (s + 2.0 * x * x),
                                 y * radial + 0.002 * (s + 2.0 * y * y) + 2.0 * -0.003 * x * y);
  const Eigen::Vector2d distorted =
      LensDistortionCalculator::Run(distortion, Eigen::Vector2d(x, y));
  EXPECT_NEAR(distorted.x(), expected.x(), 1e-15);
  EXPECT_NEAR(distorted.y(), expected.y(), 1e-15);
}

TEST(LensDistortionCalculator, FisheyeMapsTheIncidenceAngleToTheImageRadius) {
  domain::frame::LensDistortion distortion;
  distortion.set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
  distortion.set_k1(0.05);
  distortion.set_k2(0.01);
  distortion.set_k3(-0.002);
  distortion.set_k4(0.0003);
  const Eigen::Vector2d point(1.2, 0.9);
  const double theta = std::atan(point.norm());
  const double t = theta * theta;
  const double distorted_theta =
      theta * (1.0 + 0.05 * t + 0.01 * t * t - 0.002 * t * t * t + 0.0003 * t * t * t * t);
  const Eigen::Vector2d distorted = LensDistortionCalculator::Run(distortion, point);
  EXPECT_NEAR(distorted.norm(), distorted_theta, 1e-15);
  EXPECT_NEAR(distorted.x() * point.y() - distorted.y() * point.x(), 0.0, 1e-15);
  EXPECT_EQ(LensDistortionCalculator::Run(distortion, Eigen::Vector2d::Zero()),
            Eigen::Vector2d::Zero());
}

TEST(LensDistortionCalculator, FisheyeWithoutCoefficientsIsEquidistantNotPinhole) {
  domain::frame::LensDistortion distortion;
  distortion.set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
  const Eigen::Vector2d distorted =
      LensDistortionCalculator::Run(distortion, Eigen::Vector2d(1.0, 0.0));
  EXPECT_NEAR(distorted.x(), std::atan(1.0), 1e-15);
}

}  // namespace phase::core::geometry
