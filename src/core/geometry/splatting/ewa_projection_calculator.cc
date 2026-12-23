#include "core/geometry/splatting/ewa_projection_calculator.h"

#include <algorithm>
#include <cmath>

#include "core/geometry/projection/camera_point_projector.h"
#include "core/geometry/splatting/ewa_projection_jacobian_calculator.h"

namespace phase::core::geometry {

float EwaProjectionOptions::near_depth() const {
  return near_depth_;
}

void EwaProjectionOptions::set_near_depth(float near_depth) {
  near_depth_ = near_depth;
}

float EwaProjectionOptions::frustum_margin() const {
  return frustum_margin_;
}

void EwaProjectionOptions::set_frustum_margin(float frustum_margin) {
  frustum_margin_ = frustum_margin;
}

const Eigen::Vector2f& EwaProjection::mean_pixel() const {
  return mean_pixel_;
}

Eigen::Vector2f& EwaProjection::mean_pixel() {
  return mean_pixel_;
}

void EwaProjection::set_mean_pixel(const Eigen::Vector2f& mean_pixel) {
  mean_pixel_ = mean_pixel;
}

const Eigen::Matrix2f& EwaProjection::covariance_pixel() const {
  return covariance_pixel_;
}

Eigen::Matrix2f& EwaProjection::covariance_pixel() {
  return covariance_pixel_;
}

void EwaProjection::set_covariance_pixel(const Eigen::Matrix2f& covariance_pixel) {
  covariance_pixel_ = covariance_pixel;
}

float EwaProjection::opacity_compensation() const {
  return opacity_compensation_;
}

void EwaProjection::set_opacity_compensation(float opacity_compensation) {
  opacity_compensation_ = opacity_compensation;
}

bool EwaProjection::is_valid() const {
  return is_valid_;
}

void EwaProjection::set_is_valid(bool is_valid) {
  is_valid_ = is_valid;
}

EwaProjection EwaProjectionCalculator::Run(const Eigen::Vector3f& mean_world,
                                           const Eigen::Matrix3f& covariance_world,
                                           const domain::frame::PinholeCamera& camera,
                                           const EwaProjectionOptions& options) {
  EwaProjection projection;
  if (!camera.IsValid()) {
    return projection;
  }
  const CameraPointProjection mean_projection = CameraPointProjector::Run(mean_world, camera);
  const Eigen::Vector3f& point_camera = mean_projection.point_camera();
  if (!(point_camera.z() > options.near_depth())) {
    return projection;
  }

  const Eigen::Matrix<float, 2, 3> jacobian =
      EwaProjectionJacobianCalculator::Run(point_camera, camera, options.frustum_margin());
  const Eigen::Matrix<float, 2, 3> jacobian_world = jacobian * camera.rotation_camera_from_world();
  const Eigen::Matrix2f covariance_raw =
      jacobian_world * covariance_world * jacobian_world.transpose();
  const Eigen::Matrix2f covariance_symmetric = 0.5f * (covariance_raw + covariance_raw.transpose());
  const Eigen::Matrix2f covariance_dilated =
      covariance_symmetric + kDilation2d_ * Eigen::Matrix2f::Identity();

  const float determinant_raw = covariance_symmetric.determinant();
  const float determinant_dilated = covariance_dilated.determinant();
  if (!covariance_dilated.allFinite() || !(determinant_dilated > 0.0f)) {
    return projection;
  }

  const Eigen::Vector2f& mean_pixel = mean_projection.pixel();
  const float opacity_compensation =
      std::sqrt(std::max(0.0f, determinant_raw / determinant_dilated));
  projection.set_mean_pixel(mean_pixel);
  projection.set_covariance_pixel(covariance_dilated);
  projection.set_opacity_compensation(opacity_compensation);
  projection.set_is_valid(std::isfinite(mean_pixel.x()) && std::isfinite(mean_pixel.y()) &&
                          std::isfinite(opacity_compensation));
  return projection;
}

}  // namespace phase::core::geometry
