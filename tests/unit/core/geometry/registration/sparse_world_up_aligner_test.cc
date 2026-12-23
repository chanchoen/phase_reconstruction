#include "core/geometry/registration/sparse_world_up_aligner.h"

#include <gtest/gtest.h>

#include <cmath>
#include <optional>
#include <vector>

#include "core/geometry/transform/rotation_converter.h"

namespace phase::core::geometry {

static void Scene(const Eigen::Matrix3d& turn, std::vector<domain::frame::OptimizationView>* views,
                  domain::frame::SparseModel* model) {
  for (int index = 0; index < 6; ++index) {
    const double yaw = 2.0 * 3.14159265358979 * index / 6.0;
    const Eigen::Vector3d center(3.0 * std::cos(yaw), 3.0 * std::sin(yaw), 1.0);
    const Eigen::Vector3d forward = (-center).normalized();
    const Eigen::Vector3d right = forward.cross(Eigen::Vector3d::UnitZ()).normalized();
    Eigen::Matrix3d world_from_camera;
    world_from_camera.col(0) = right;
    world_from_camera.col(1) = forward.cross(right);
    world_from_camera.col(2) = forward;
    const Eigen::Matrix3d camera_from_world = world_from_camera.transpose() * turn.transpose();
    const Eigen::Vector3d translation = -(camera_from_world * (turn * center));
    domain::frame::OptimizationView view;
    view.camera().rotation_camera_from_world() = camera_from_world.cast<float>();
    view.camera().translation_camera_from_world() = translation.cast<float>();
    views->push_back(view);
    domain::frame::SparseImage image;
    image.set_quaternion_camera_from_world(RotationConverter::ToQuaternion(camera_from_world));
    image.set_translation_camera_from_world(translation);
    model->images().push_back(image);
  }
  model->point_positions().resize(1, 3);
  model->point_positions().row(0) =
      (turn * Eigen::Vector3d(0.0, 0.0, 0.5)).cast<float>().transpose();
}

TEST(SparseWorldUpAlignerTest, TurnsCamerasAndPointsTogetherSoUpIsZ) {
  const Eigen::Matrix3d turn =
      Eigen::AngleAxisd(2.0, Eigen::Vector3d(1.0, 0.4, -0.2).normalized()).toRotationMatrix();
  std::vector<domain::frame::OptimizationView> views;
  domain::frame::SparseModel model;
  Scene(turn, &views, &model);
  const Eigen::Vector3f seen_before =
      views[0].camera().rotation_camera_from_world() * model.point_positions().row(0).transpose() +
      views[0].camera().translation_camera_from_world();

  const std::optional<CameraUpRotation> up = SparseWorldUpAligner::Run(&views, &model);

  ASSERT_TRUE(up.has_value());
  const Eigen::Vector3f point = model.point_positions().row(0).transpose();
  EXPECT_NEAR(point.x(), 0.0f, 1e-4f);
  EXPECT_NEAR(point.y(), 0.0f, 1e-4f);
  EXPECT_NEAR(point.z(), 0.5f, 1e-4f);
  for (const auto& view : views) {
    EXPECT_NEAR(view.camera().CenterInWorld().z(), 1.0f, 1e-4f);
  }
  const Eigen::Vector3f seen_after = views[0].camera().rotation_camera_from_world() * point +
                                     views[0].camera().translation_camera_from_world();
  EXPECT_LT((seen_after - seen_before).norm(), 1e-4f);
  const Eigen::Matrix3d image_rotation =
      RotationConverter::ToMatrix(model.images()[0].quaternion_camera_from_world());
  EXPECT_LT((image_rotation.cast<float>() - views[0].camera().rotation_camera_from_world()).norm(),
            1e-4f);
}

TEST(SparseWorldUpAlignerTest, LeavesAnUprightWorldAlone) {
  std::vector<domain::frame::OptimizationView> views;
  domain::frame::SparseModel model;
  Scene(Eigen::Matrix3d::Identity(), &views, &model);
  const Eigen::MatrixXf points = model.point_positions();
  EXPECT_FALSE(SparseWorldUpAligner::Run(&views, &model).has_value());
  EXPECT_EQ(model.point_positions(), points);
}

}  // namespace phase::core::geometry
