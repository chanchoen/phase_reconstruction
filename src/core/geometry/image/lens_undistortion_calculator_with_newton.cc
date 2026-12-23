#include "core/geometry/image/lens_undistortion_calculator_with_newton.h"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/geometry/image/lens_distortion_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::Vector2d> LensUndistortionCalculatorWithNewton::Run(
    const domain::frame::LensDistortion& distortion, const Eigen::Vector2d& distorted) {
  if (!distorted.allFinite()) {
    return std::nullopt;
  }
  switch (distortion.model()) {
    case domain::frame::LensDistortionModel::kNone:
      return distorted;
    case domain::frame::LensDistortionModel::kRadialTangential:
      return SolveRadialTangential(distortion, distorted);
    case domain::frame::LensDistortionModel::kEquidistantFisheye:
      return SolveFisheye(distortion, distorted);
  }
  return std::nullopt;
}

std::optional<Eigen::Vector2d> LensUndistortionCalculatorWithNewton::SolveRadialTangential(
    const domain::frame::LensDistortion& distortion, const Eigen::Vector2d& distorted) {
  Eigen::Vector2d point = distorted;
  Eigen::Vector2d residual = LensDistortionCalculator::Run(distortion, point) - distorted;
  double residual_norm = residual.norm();
  for (int iteration = 0; iteration < kMaxIterations_; ++iteration) {
    if (residual_norm < kResidualTolerance_) {
      break;
    }
    const Eigen::Matrix2d jacobian = RadialTangentialJacobian(distortion, point);
    const double determinant = jacobian.determinant();
    if (!std::isfinite(determinant) || determinant <= 0.0) {
      return std::nullopt;
    }
    Eigen::Vector2d step = jacobian.inverse() * residual;
    bool is_reduced = false;
    for (int halving = 0; halving <= kMaxStepHalvings_; ++halving) {
      const Eigen::Vector2d candidate = point - step;
      const Eigen::Vector2d candidate_residual =
          LensDistortionCalculator::Run(distortion, candidate) - distorted;
      const double candidate_norm = candidate_residual.norm();
      if (std::isfinite(candidate_norm) && candidate_norm < residual_norm) {
        point = candidate;
        residual = candidate_residual;
        residual_norm = candidate_norm;
        is_reduced = true;
        break;
      }
      step *= 0.5;
    }
    if (!is_reduced) {
      break;
    }
  }
  if (!(residual_norm < kResidualTolerance_) || !point.allFinite()) {
    return std::nullopt;
  }
  const double determinant = RadialTangentialJacobian(distortion, point).determinant();
  if (!std::isfinite(determinant) || determinant <= 0.0) {
    return std::nullopt;
  }
  return point;
}

std::optional<Eigen::Vector2d> LensUndistortionCalculatorWithNewton::SolveFisheye(
    const domain::frame::LensDistortion& distortion, const Eigen::Vector2d& distorted) {
  const double distorted_theta = distorted.norm();
  if (distorted_theta == 0.0) {
    return distorted;
  }
  const double max_theta = std::numbers::pi / 2.0;
  const double k1 = distortion.k1();
  const double k2 = distortion.k2();
  const double k3 = distortion.k3();
  const double k4 = distortion.k4();
  double theta = std::min(distorted_theta, max_theta);
  double residual = 0.0;
  double slope = 0.0;
  bool is_converged = false;
  for (int iteration = 0; iteration < kMaxIterations_; ++iteration) {
    const double squared = theta * theta;
    residual =
        theta * LensDistortionCalculator::RadialFactor(distortion, squared) - distorted_theta;
    slope = 1.0 +
            squared * (3.0 * k1 + squared * (5.0 * k2 + squared * (7.0 * k3 + squared * 9.0 * k4)));
    if (std::abs(residual) < kResidualTolerance_) {
      is_converged = true;
      break;
    }
    if (!std::isfinite(slope) || slope <= 0.0) {
      return std::nullopt;
    }
    theta = std::clamp(theta - residual / slope, 0.0, max_theta);
  }
  if (!is_converged || !(slope > 0.0) || !(theta < max_theta)) {
    return std::nullopt;
  }
  const Eigen::Vector2d point = distorted * (std::tan(theta) / distorted_theta);
  if (!point.allFinite()) {
    return std::nullopt;
  }
  return point;
}

Eigen::Matrix2d LensUndistortionCalculatorWithNewton::RadialTangentialJacobian(
    const domain::frame::LensDistortion& distortion, const Eigen::Vector2d& point) {
  const double x = point.x();
  const double y = point.y();
  const double squared = x * x + y * y;
  const double k1 = distortion.k1();
  const double k2 = distortion.k2();
  const double k3 = distortion.k3();
  const double k4 = distortion.k4();
  const double k5 = distortion.k5();
  const double k6 = distortion.k6();
  const double p1 = distortion.p1();
  const double p2 = distortion.p2();
  const double numerator = 1.0 + squared * (k1 + squared * (k2 + squared * k3));
  const double denominator = 1.0 + squared * (k4 + squared * (k5 + squared * k6));
  const double numerator_slope = k1 + squared * (2.0 * k2 + squared * 3.0 * k3);
  const double denominator_slope = k4 + squared * (2.0 * k5 + squared * 3.0 * k6);
  const double radial = numerator / denominator;
  const double radial_slope =
      (numerator_slope * denominator - numerator * denominator_slope) / (denominator * denominator);
  Eigen::Matrix2d jacobian;
  jacobian(0, 0) = radial + 2.0 * x * x * radial_slope + 2.0 * p1 * y + 6.0 * p2 * x;
  jacobian(0, 1) = 2.0 * x * y * radial_slope + 2.0 * p1 * x + 2.0 * p2 * y;
  jacobian(1, 0) = jacobian(0, 1);
  jacobian(1, 1) = radial + 2.0 * y * y * radial_slope + 6.0 * p1 * y + 2.0 * p2 * x;
  return jacobian;
}

}  // namespace phase::core::geometry
