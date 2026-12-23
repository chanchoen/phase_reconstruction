#ifndef CORE_GEOMETRY_SPLATTING_EWA_PROJECTION_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_EWA_PROJECTION_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {
class EwaProjectionOptions {
 public:
  float near_depth() const;
  void set_near_depth(float near_depth);
  float frustum_margin() const;
  void set_frustum_margin(float frustum_margin);

 private:
  float near_depth_ = 0.01f;
  float frustum_margin_ = 1.3f;
};

class EwaProjection {
 public:
  const Eigen::Vector2f& mean_pixel() const;
  Eigen::Vector2f& mean_pixel();
  void set_mean_pixel(const Eigen::Vector2f& mean_pixel);
  const Eigen::Matrix2f& covariance_pixel() const;
  Eigen::Matrix2f& covariance_pixel();
  void set_covariance_pixel(const Eigen::Matrix2f& covariance_pixel);
  float opacity_compensation() const;
  void set_opacity_compensation(float opacity_compensation);
  bool is_valid() const;
  void set_is_valid(bool is_valid);

 private:
  Eigen::Vector2f mean_pixel_ = Eigen::Vector2f::Zero();
  Eigen::Matrix2f covariance_pixel_ = Eigen::Matrix2f::Zero();
  float opacity_compensation_ = 0.0f;
  bool is_valid_ = false;
};

class EwaProjectionCalculator {
 public:
  static constexpr float kDilation2d_ = 0.1f;

  static EwaProjection Run(const Eigen::Vector3f& mean_world,
                           const Eigen::Matrix3f& covariance_world,
                           const domain::frame::PinholeCamera& camera,
                           const EwaProjectionOptions& options = EwaProjectionOptions{});
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_EWA_PROJECTION_CALCULATOR_H_
