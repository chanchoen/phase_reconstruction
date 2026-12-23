#ifndef TEST_UNIT_CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_TEST_SUPPORT_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"

namespace phase::core::geometry::test_support {
struct SamplingView {
  domain::frame::PinholeCamera camera;
  domain::frame::RenderedImage target;
};

inline SamplingView MakeView() {
  SamplingView view;
  view.camera.set_width(40);
  view.camera.set_height(30);
  view.camera.set_fx(50.0f);
  view.camera.set_fy(50.0f);
  view.camera.set_cx(20.0f);
  view.camera.set_cy(15.0f);
  const Eigen::Matrix3f world_from_camera =
      Eigen::AngleAxisf(0.4f, Eigen::Vector3f::UnitZ()).toRotationMatrix();
  const Eigen::Vector3f center(1.0f, 2.0f, 0.5f);
  view.camera.rotation_camera_from_world() = world_from_camera.transpose();
  view.camera.translation_camera_from_world() = -world_from_camera.transpose() * center;
  Eigen::MatrixXf& red = view.target.red();
  Eigen::MatrixXf& green = view.target.green();
  red.resize(30, 40);
  green.resize(30, 40);
  view.target.blue().setConstant(30, 40, 0.5f);
  for (int y = 0; y < 30; ++y) {
    for (int x = 0; x < 40; ++x) {
      red(y, x) = static_cast<float>(x) / 40.0f;
      green(y, x) = static_cast<float>(y) / 30.0f;
    }
  }
  return view;
}

inline Eigen::Vector3f ToCamera(const Eigen::Matrix3f& rotation_camera_from_world,
                                const Eigen::Vector3f& translation_camera_from_world,
                                const Eigen::Vector3f& world) {
  return rotation_camera_from_world * world + translation_camera_from_world;
}

}  // namespace phase::core::geometry::test_support

#endif  // TEST_UNIT_CORE_GEOMETRY_SAMPLING_SPARSE_POINT_CALCULATOR_TEST_SUPPORT_H_
