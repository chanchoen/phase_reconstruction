#ifndef CORE_GEOMETRY_IMAGE_UNDISTORTED_PINHOLE_INTRINSICS_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_UNDISTORTED_PINHOLE_INTRINSICS_CALCULATOR_H_

#include <optional>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/distorted_camera.h"
#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class UndistortedPinholeIntrinsics {
 public:
  const domain::frame::PinholeCamera& camera() const;
  domain::frame::PinholeCamera& camera();
  void set_camera(const domain::frame::PinholeCamera& camera);
  double focal_scale() const;
  void set_focal_scale(double focal_scale);
  double valid_focal_scale() const;
  void set_valid_focal_scale(double valid_focal_scale);
  double source_horizontal_fov() const;
  void set_source_horizontal_fov(double source_horizontal_fov);
  double source_vertical_fov() const;
  void set_source_vertical_fov(double source_vertical_fov);
  double horizontal_fov() const;
  void set_horizontal_fov(double horizontal_fov);
  double vertical_fov() const;
  void set_vertical_fov(double vertical_fov);

 private:
  domain::frame::PinholeCamera camera_;
  double focal_scale_ = 1.0;
  double valid_focal_scale_ = 1.0;
  double source_horizontal_fov_ = 0.0;
  double source_vertical_fov_ = 0.0;
  double horizontal_fov_ = 0.0;
  double vertical_fov_ = 0.0;
};

class UndistortedPinholeIntrinsicsCalculator {
 public:
  static std::optional<UndistortedPinholeIntrinsics> Run(
      const domain::frame::DistortedCamera& camera);

  static constexpr double kMinFocalScale_ = 0.75;
  static constexpr const char* kCropRule_ = "max_valid_fov_min_focal_0.75";

 private:
  static bool IsValidScale(const domain::frame::DistortedCamera& camera, double scale);
  static bool IsValidSample(const domain::frame::PinholeCamera& source,
                            const domain::frame::LensDistortion& distortion,
                            const Eigen::Vector2d& output_pixel, double scale);
  static double EdgeAngle(const domain::frame::DistortedCamera& camera,
                          const Eigen::Vector2d& pixel, int axis);

  static constexpr double kMinScale_ = 1.0 / 64.0;
  static constexpr double kMaxScale_ = 64.0;
  static constexpr int kBisectionSteps_ = 60;
  static constexpr double kScaleMargin_ = 1e-6;
  static constexpr double kRoundTripTolerance_ = 1e-6;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_UNDISTORTED_PINHOLE_INTRINSICS_CALCULATOR_H_
