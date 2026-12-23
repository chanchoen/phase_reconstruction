#ifndef TEST_UNIT_CORE_GEOMETRY_IMAGE_DISTORTED_CAMERA_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_GEOMETRY_IMAGE_DISTORTED_CAMERA_TEST_SUPPORT_H_

#include "domain/frame/distorted_camera.h"

namespace phase::core::geometry::test_support {

inline domain::frame::DistortedCamera ScannetDslrFisheye() {
  domain::frame::DistortedCamera camera;
  camera.pinhole().set_width(1752);
  camera.pinhole().set_height(1168);
  camera.pinhole().set_fx(615.6242422392195f);
  camera.pinhole().set_fy(618.4946019037377f);
  camera.pinhole().set_cx(880.2934171549766f);
  camera.pinhole().set_cy(590.0591417837228f);
  camera.distortion().set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
  camera.distortion().set_k1(0.05817487585146512);
  camera.distortion().set_k2(0.009166881112812981);
  camera.distortion().set_k3(-0.0017620324862838725);
  camera.distortion().set_k4(0.0003220672137065519);
  return camera;
}

inline domain::frame::DistortedCamera ScannetIphoneOpencv() {
  domain::frame::DistortedCamera camera;
  camera.pinhole().set_width(1920);
  camera.pinhole().set_height(1440);
  camera.pinhole().set_fx(1434.41f);
  camera.pinhole().set_fy(1436.08f);
  camera.pinhole().set_cx(957.216f);
  camera.pinhole().set_cy(722.947f);
  camera.distortion().set_model(domain::frame::LensDistortionModel::kRadialTangential);
  camera.distortion().set_k1(0.0674058);
  camera.distortion().set_k2(-0.0794062);
  camera.distortion().set_p1(-0.000195078);
  camera.distortion().set_p2(0.000116908);
  return camera;
}

inline domain::frame::DistortedCamera RationalBarrel() {
  domain::frame::DistortedCamera camera;
  camera.pinhole().set_width(640);
  camera.pinhole().set_height(480);
  camera.pinhole().set_fx(420.0f);
  camera.pinhole().set_fy(418.0f);
  camera.pinhole().set_cx(321.5f);
  camera.pinhole().set_cy(238.25f);
  camera.distortion().set_model(domain::frame::LensDistortionModel::kRadialTangential);
  camera.distortion().set_k1(-0.28);
  camera.distortion().set_k2(0.09);
  camera.distortion().set_k3(-0.012);
  camera.distortion().set_k4(0.02);
  camera.distortion().set_k5(-0.004);
  camera.distortion().set_k6(0.001);
  camera.distortion().set_p1(0.0008);
  camera.distortion().set_p2(-0.0005);
  return camera;
}

inline domain::frame::DistortedCamera SimpleRadial() {
  domain::frame::DistortedCamera camera;
  camera.pinhole().set_width(800);
  camera.pinhole().set_height(600);
  camera.pinhole().set_fx(700.0f);
  camera.pinhole().set_fy(700.0f);
  camera.pinhole().set_cx(400.0f);
  camera.pinhole().set_cy(300.0f);
  camera.distortion().set_model(domain::frame::LensDistortionModel::kRadialTangential);
  camera.distortion().set_k1(-0.12);
  return camera;
}

}  // namespace phase::core::geometry::test_support

#endif  // TEST_UNIT_CORE_GEOMETRY_IMAGE_DISTORTED_CAMERA_TEST_SUPPORT_H_
