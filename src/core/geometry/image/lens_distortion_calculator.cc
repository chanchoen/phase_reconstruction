#include "core/geometry/image/lens_distortion_calculator.h"

#include <cmath>

namespace phase::core::geometry {

Eigen::Vector2d LensDistortionCalculator::Run(const domain::frame::LensDistortion& distortion,
                                              const Eigen::Vector2d& undistorted) {
  const double x = undistorted.x();
  const double y = undistorted.y();
  const double squared_radius = x * x + y * y;
  switch (distortion.model()) {
    case domain::frame::LensDistortionModel::kNone:
      return undistorted;
    case domain::frame::LensDistortionModel::kRadialTangential: {
      const double radial = RadialFactor(distortion, squared_radius);
      const double p1 = distortion.p1();
      const double p2 = distortion.p2();
      return Eigen::Vector2d(x * radial + 2.0 * p1 * x * y + p2 * (squared_radius + 2.0 * x * x),
                             y * radial + p1 * (squared_radius + 2.0 * y * y) + 2.0 * p2 * x * y);
    }
    case domain::frame::LensDistortionModel::kEquidistantFisheye: {
      const double radius = std::sqrt(squared_radius);
      if (radius == 0.0) {
        return undistorted;
      }
      const double theta = std::atan(radius);
      const double distorted_theta = theta * RadialFactor(distortion, theta * theta);
      return undistorted * (distorted_theta / radius);
    }
  }
  return undistorted;
}

double LensDistortionCalculator::RadialFactor(const domain::frame::LensDistortion& distortion,
                                              double squared) {
  switch (distortion.model()) {
    case domain::frame::LensDistortionModel::kNone:
      return 1.0;
    case domain::frame::LensDistortionModel::kRadialTangential: {
      const double numerator =
          1.0 +
          squared * (distortion.k1() + squared * (distortion.k2() + squared * distortion.k3()));
      const double denominator =
          1.0 +
          squared * (distortion.k4() + squared * (distortion.k5() + squared * distortion.k6()));
      return numerator / denominator;
    }
    case domain::frame::LensDistortionModel::kEquidistantFisheye:
      return 1.0 + squared * (distortion.k1() +
                              squared * (distortion.k2() +
                                         squared * (distortion.k3() + squared * distortion.k4())));
  }
  return 1.0;
}

}  // namespace phase::core::geometry
