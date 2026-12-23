#include "core/geometry/projection/camera_point_projector.h"

namespace phase::core::geometry {

const Eigen::Vector3f& CameraPointProjection::point_camera() const {
  return point_camera_;
}

Eigen::Vector3f& CameraPointProjection::point_camera() {
  return point_camera_;
}

void CameraPointProjection::set_point_camera(const Eigen::Vector3f& point_camera) {
  point_camera_ = point_camera;
}

const Eigen::Vector2f& CameraPointProjection::pixel() const {
  return pixel_;
}

Eigen::Vector2f& CameraPointProjection::pixel() {
  return pixel_;
}

void CameraPointProjection::set_pixel(const Eigen::Vector2f& pixel) {
  pixel_ = pixel;
}

bool CameraPointProjection::is_in_front() const {
  return is_in_front_;
}

void CameraPointProjection::set_is_in_front(bool is_in_front) {
  is_in_front_ = is_in_front;
}

CameraPointProjection CameraPointProjector::Run(const Eigen::Vector3f& point_world,
                                                const domain::frame::PinholeCamera& camera) {
  CameraPointProjection projection;
  const Eigen::Vector3f point_camera =
      camera.rotation_camera_from_world() * point_world + camera.translation_camera_from_world();
  projection.set_point_camera(point_camera);
  const float depth = point_camera.z();
  const bool is_in_front = depth > 0.0f;
  projection.set_is_in_front(is_in_front);
  if (!is_in_front) {
    return projection;
  }
  projection.set_pixel(Eigen::Vector2f(camera.fx() * point_camera.x() / depth + camera.cx(),
                                       camera.fy() * point_camera.y() / depth + camera.cy()));
  return projection;
}

}  // namespace phase::core::geometry
