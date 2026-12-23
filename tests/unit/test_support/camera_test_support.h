#ifndef TEST_UNIT_TEST_SUPPORT_CAMERA_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_CAMERA_TEST_SUPPORT_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::test_support {

inline domain::frame::PinholeCamera MakeCamera(int width, int height, float focal_length) {
  domain::frame::PinholeCamera camera;
  camera.set_width(width);
  camera.set_height(height);
  camera.set_fx(focal_length);
  camera.set_fy(focal_length);
  camera.set_cx(0.5f * static_cast<float>(width));
  camera.set_cy(0.5f * static_cast<float>(height));
  return camera;
}

inline domain::frame::PinholeCamera MakeCameraLookingAtOrigin(int width, int height,
                                                              float focal_length,
                                                              const Eigen::Vector3f& center) {
  domain::frame::PinholeCamera camera = MakeCamera(width, height, focal_length);
  const Eigen::Vector3f forward = (-center).normalized();
  const Eigen::Vector3f right = forward.cross(Eigen::Vector3f::UnitZ()).normalized();
  const Eigen::Vector3f down = forward.cross(right);
  camera.rotation_camera_from_world().row(0) = right.transpose();
  camera.rotation_camera_from_world().row(1) = down.transpose();
  camera.rotation_camera_from_world().row(2) = forward.transpose();
  camera.translation_camera_from_world() = -camera.rotation_camera_from_world() * center;
  return camera;
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_CAMERA_TEST_SUPPORT_H_
