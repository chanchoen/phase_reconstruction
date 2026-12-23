#ifndef CORE_GEOMETRY_PROJECTION_CAMERA_POINT_PROJECTOR_H_
#define CORE_GEOMETRY_PROJECTION_CAMERA_POINT_PROJECTOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class CameraPointProjection {
 public:
  const Eigen::Vector3f& point_camera() const;
  Eigen::Vector3f& point_camera();
  void set_point_camera(const Eigen::Vector3f& point_camera);
  const Eigen::Vector2f& pixel() const;
  Eigen::Vector2f& pixel();
  void set_pixel(const Eigen::Vector2f& pixel);
  bool is_in_front() const;
  void set_is_in_front(bool is_in_front);

 private:
  Eigen::Vector3f point_camera_ = Eigen::Vector3f::Zero();
  Eigen::Vector2f pixel_ = Eigen::Vector2f::Zero();
  bool is_in_front_ = false;
};

class CameraPointProjector {
 public:
  static CameraPointProjection Run(const Eigen::Vector3f& point_world,
                                   const domain::frame::PinholeCamera& camera);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_PROJECTION_CAMERA_POINT_PROJECTOR_H_
