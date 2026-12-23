#include "core/io/pose_model/sparse_model_camera_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "domain/frame/sparse_model.h"

namespace phase::core::io {

static domain::frame::SparseCamera Camera(std::uint32_t id, domain::frame::SparseCameraModel model,
                                          std::vector<double> params) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(id);
  camera.set_model(model);
  camera.set_width(64);
  camera.set_height(48);
  camera.params() = std::move(params);
  return camera;
}

static domain::frame::SparseImage Image(std::uint32_t id, std::uint32_t camera_id,
                                        std::string name) {
  domain::frame::SparseImage image;
  image.set_image_id(id);
  image.set_camera_id(camera_id);
  image.set_name(name);
  image.set_translation_camera_from_world(Eigen::Vector3d(0.5, 0.0, 0.0));
  return image;
}

TEST(SparseModelCameraCalculator, KeepsPinholeCamerasAndUndistortsDistortedOnes) {
  domain::frame::SparseModel model;
  model.cameras().emplace(
      1, Camera(1, domain::frame::SparseCameraModel::kPinhole, {50.0, 50.0, 32.0, 24.0}));
  model.cameras().emplace(2, Camera(2, domain::frame::SparseCameraModel::kOpencv,
                                    {50.0, 50.0, 32.0, 24.0, 0.05, 0.0, 0.0, 0.0}));
  model.set_images({Image(1, 1, "a.png"), Image(2, 2, "b.png"), Image(3, 9, "c.png")});
  const SparseModelCameras cameras = SparseModelCameraCalculator::Run(model);
  ASSERT_EQ(cameras.image_names(), (std::vector<std::string>{"a.png", "b.png"}));
  EXPECT_EQ(cameras.skipped_image_names(), std::vector<std::string>{"c.png"});
  EXPECT_FLOAT_EQ(cameras.cameras()[0].fx(), 50.0f);
  EXPECT_EQ(cameras.cameras()[0].width(), 64);
  EXPECT_TRUE(cameras.cameras()[1].IsValid());
  EXPECT_FLOAT_EQ(cameras.cameras()[1].translation_camera_from_world().x(), 0.5f);
}

}  // namespace phase::core::io
