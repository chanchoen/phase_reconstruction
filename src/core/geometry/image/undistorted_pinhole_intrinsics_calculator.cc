#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/geometry/image/lens_distortion_calculator.h"
#include "core/geometry/image/lens_undistortion_calculator_with_newton.h"

namespace phase::core::geometry {

std::optional<UndistortedPinholeIntrinsics> UndistortedPinholeIntrinsicsCalculator::Run(
    const domain::frame::DistortedCamera& camera) {
  const domain::frame::PinholeCamera& source = camera.pinhole();
  if (!source.IsValid() || !std::isfinite(source.fx()) || !std::isfinite(source.fy()) ||
      !std::isfinite(source.cx()) || !std::isfinite(source.cy())) {
    return std::nullopt;
  }
  if (!(source.cx() > 0.0f && source.cx() < static_cast<float>(source.width()) &&
        source.cy() > 0.0f && source.cy() < static_cast<float>(source.height()))) {
    return std::nullopt;
  }
  if (!IsValidScale(camera, kMaxScale_)) {
    return std::nullopt;
  }
  double valid_scale = kMaxScale_;
  if (IsValidScale(camera, kMinScale_)) {
    valid_scale = kMinScale_;
  } else {
    double invalid_scale = kMinScale_;
    for (int step = 0; step < kBisectionSteps_; ++step) {
      const double middle = std::sqrt(invalid_scale * valid_scale);
      if (IsValidScale(camera, middle)) {
        valid_scale = middle;
      } else {
        invalid_scale = middle;
      }
    }
  }

  UndistortedPinholeIntrinsics result;
  result.set_valid_focal_scale(valid_scale);
  const double focal_scale = std::max(valid_scale * (1.0 + kScaleMargin_), kMinFocalScale_);
  result.set_focal_scale(focal_scale);
  result.set_camera(source);
  domain::frame::PinholeCamera& output = result.camera();
  output.set_fx(static_cast<float>(focal_scale * static_cast<double>(source.fx())));
  output.set_fy(static_cast<float>(focal_scale * static_cast<double>(source.fy())));
  const double width = static_cast<double>(source.width());
  const double height = static_cast<double>(source.height());
  const double cx = static_cast<double>(source.cx());
  const double cy = static_cast<double>(source.cy());
  result.set_source_horizontal_fov(EdgeAngle(camera, Eigen::Vector2d(width, cy), 0) -
                                   EdgeAngle(camera, Eigen::Vector2d(0.0, cy), 0));
  result.set_source_vertical_fov(EdgeAngle(camera, Eigen::Vector2d(cx, height), 1) -
                                 EdgeAngle(camera, Eigen::Vector2d(cx, 0.0), 1));
  const double fx = static_cast<double>(output.fx());
  const double fy = static_cast<double>(output.fy());
  result.set_horizontal_fov(std::atan((width - cx) / fx) + std::atan(cx / fx));
  result.set_vertical_fov(std::atan((height - cy) / fy) + std::atan(cy / fy));
  return result;
}

bool UndistortedPinholeIntrinsicsCalculator::IsValidScale(
    const domain::frame::DistortedCamera& camera, double scale) {
  const domain::frame::PinholeCamera& source = camera.pinhole();
  const domain::frame::LensDistortion& distortion = camera.distortion();
  const int width = source.width();
  const int height = source.height();
  for (int column = 0; column < width; ++column) {
    const double u = static_cast<double>(column) + 0.5;
    if (!IsValidSample(source, distortion, Eigen::Vector2d(u, 0.5), scale) ||
        !IsValidSample(source, distortion, Eigen::Vector2d(u, static_cast<double>(height) - 0.5),
                       scale)) {
      return false;
    }
  }
  for (int row = 0; row < height; ++row) {
    const double v = static_cast<double>(row) + 0.5;
    if (!IsValidSample(source, distortion, Eigen::Vector2d(0.5, v), scale) ||
        !IsValidSample(source, distortion, Eigen::Vector2d(static_cast<double>(width) - 0.5, v),
                       scale)) {
      return false;
    }
  }
  return true;
}

bool UndistortedPinholeIntrinsicsCalculator::IsValidSample(
    const domain::frame::PinholeCamera& source, const domain::frame::LensDistortion& distortion,
    const Eigen::Vector2d& output_pixel, double scale) {
  const double fx = static_cast<double>(source.fx());
  const double fy = static_cast<double>(source.fy());
  const double cx = static_cast<double>(source.cx());
  const double cy = static_cast<double>(source.cy());
  const Eigen::Vector2d undistorted((output_pixel.x() - cx) / (scale * fx),
                                    (output_pixel.y() - cy) / (scale * fy));
  const Eigen::Vector2d distorted = LensDistortionCalculator::Run(distortion, undistorted);
  if (!distorted.allFinite()) {
    return false;
  }
  const double u = fx * distorted.x() + cx;
  const double v = fy * distorted.y() + cy;
  if (!(u >= 0.5 && u <= static_cast<double>(source.width()) - 0.5 && v >= 0.5 &&
        v <= static_cast<double>(source.height()) - 0.5)) {
    return false;
  }
  const std::optional<Eigen::Vector2d> recovered =
      LensUndistortionCalculatorWithNewton::Run(distortion, distorted);
  return recovered.has_value() &&
         (*recovered - undistorted).norm() <= kRoundTripTolerance_ * (1.0 + undistorted.norm());
}

double UndistortedPinholeIntrinsicsCalculator::EdgeAngle(
    const domain::frame::DistortedCamera& camera, const Eigen::Vector2d& pixel, int axis) {
  const domain::frame::PinholeCamera& source = camera.pinhole();
  const Eigen::Vector2d distorted(
      (pixel.x() - static_cast<double>(source.cx())) / static_cast<double>(source.fx()),
      (pixel.y() - static_cast<double>(source.cy())) / static_cast<double>(source.fy()));
  const std::optional<Eigen::Vector2d> undistorted =
      LensUndistortionCalculatorWithNewton::Run(camera.distortion(), distorted);
  if (!undistorted.has_value()) {
    return distorted(axis) < 0.0 ? -std::numbers::pi / 2.0 : std::numbers::pi / 2.0;
  }
  return std::atan((*undistorted)(axis));
}

const domain::frame::PinholeCamera& UndistortedPinholeIntrinsics::camera() const {
  return camera_;
}

domain::frame::PinholeCamera& UndistortedPinholeIntrinsics::camera() {
  return camera_;
}

void UndistortedPinholeIntrinsics::set_camera(const domain::frame::PinholeCamera& camera) {
  camera_ = camera;
}

double UndistortedPinholeIntrinsics::focal_scale() const {
  return focal_scale_;
}

void UndistortedPinholeIntrinsics::set_focal_scale(double focal_scale) {
  focal_scale_ = focal_scale;
}

double UndistortedPinholeIntrinsics::valid_focal_scale() const {
  return valid_focal_scale_;
}

void UndistortedPinholeIntrinsics::set_valid_focal_scale(double valid_focal_scale) {
  valid_focal_scale_ = valid_focal_scale;
}

double UndistortedPinholeIntrinsics::source_horizontal_fov() const {
  return source_horizontal_fov_;
}

void UndistortedPinholeIntrinsics::set_source_horizontal_fov(double source_horizontal_fov) {
  source_horizontal_fov_ = source_horizontal_fov;
}

double UndistortedPinholeIntrinsics::source_vertical_fov() const {
  return source_vertical_fov_;
}

void UndistortedPinholeIntrinsics::set_source_vertical_fov(double source_vertical_fov) {
  source_vertical_fov_ = source_vertical_fov;
}

double UndistortedPinholeIntrinsics::horizontal_fov() const {
  return horizontal_fov_;
}

void UndistortedPinholeIntrinsics::set_horizontal_fov(double horizontal_fov) {
  horizontal_fov_ = horizontal_fov;
}

double UndistortedPinholeIntrinsics::vertical_fov() const {
  return vertical_fov_;
}

void UndistortedPinholeIntrinsics::set_vertical_fov(double vertical_fov) {
  vertical_fov_ = vertical_fov;
}

}  // namespace phase::core::geometry
