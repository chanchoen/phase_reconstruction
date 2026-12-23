#include "core/geometry/projection/camera_pixel_back_projector.h"

#include <gtest/gtest.h>

#include "core/geometry/projection/camera_point_projector.h"

namespace phase::core::geometry {

static domain::frame::PinholeCamera MakeCamera() {
  domain::frame::PinholeCamera camera;
  camera.set_width(64);
  camera.set_height(48);
  camera.set_fx(100.0f);
  camera.set_fy(80.0f);
  camera.set_cx(32.0f);
  camera.set_cy(24.0f);
  return camera;
}

TEST(CameraPixelBackProjectorTest, PutsThePixelCentreAtTheGivenDepth) {
  const Eigen::Vector3f point = CameraPixelBackProjector::Run(MakeCamera(), 41, 19, 2.0f);

  EXPECT_FLOAT_EQ(point.x(), 2.0f * 9.5f / 100.0f);
  EXPECT_FLOAT_EQ(point.y(), 2.0f * -4.5f / 80.0f);
  EXPECT_FLOAT_EQ(point.z(), 2.0f);
}

TEST(CameraPixelBackProjectorTest, ProjectsBackOntoThePixelCentre) {
  const domain::frame::PinholeCamera camera = MakeCamera();
  const Eigen::Vector3f point = CameraPixelBackProjector::Run(camera, 10, 30, 3.0f);

  const CameraPointProjection projection = CameraPointProjector::Run(point, camera);

  ASSERT_TRUE(projection.is_in_front());
  EXPECT_NEAR(projection.pixel().x(), 10.5f, 1e-4f);
  EXPECT_NEAR(projection.pixel().y(), 30.5f, 1e-4f);
}

}  // namespace phase::core::geometry
