#include "core/io/pose_model/pose_model_camera_table.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace phase::core::io {

static domain::frame::SparseCamera MakeCamera(std::uint32_t camera_id) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(camera_id);
  camera.set_width(64);
  camera.set_height(48);
  camera.set_params({50.0, 50.0, 32.0, 24.0});
  return camera;
}

TEST(PoseModelCameraTableTest, SupportedAndSkippedCamerasMoveIntoTheModel) {
  PoseModelCameraTable table;
  EXPECT_TRUE(table.AddSupported(MakeCamera(1)));
  EXPECT_TRUE(table.AddSkipped(MakeCamera(2), "FOV"));
  EXPECT_TRUE(table.HasSupportedCamera(1));
  EXPECT_FALSE(table.HasSupportedCamera(2));
  EXPECT_TRUE(table.HasSkippedCamera(2));
  EXPECT_FALSE(table.HasSkippedCamera(1));

  domain::frame::SparseModel model;
  table.MoveInto(&model);
  ASSERT_EQ(model.cameras().size(), 1u);
  EXPECT_TRUE(model.cameras().contains(1));
  ASSERT_EQ(model.skipped_camera_ids().size(), 1u);
  EXPECT_EQ(model.skipped_camera_ids()[0], 2u);
  EXPECT_EQ(model.skipped_camera_models().at(2), "FOV");
}

TEST(PoseModelCameraTableTest, DuplicateIdsAreRejectedAcrossSupportedAndSkipped) {
  PoseModelCameraTable table;
  ASSERT_TRUE(table.AddSupported(MakeCamera(1)));
  ASSERT_TRUE(table.AddSkipped(MakeCamera(2), "FOV"));
  EXPECT_FALSE(table.AddSupported(MakeCamera(1)));
  EXPECT_FALSE(table.AddSkipped(MakeCamera(1), "FOV"));
  EXPECT_FALSE(table.AddSupported(MakeCamera(2)));
  EXPECT_FALSE(table.AddSkipped(MakeCamera(2), "FOV"));
}

TEST(PoseModelCameraTableTest, NonFiniteParametersAreRejectedForEveryCamera) {
  PoseModelCameraTable table;
  domain::frame::SparseCamera camera = MakeCamera(1);
  camera.params()[0] = std::numeric_limits<double>::quiet_NaN();
  EXPECT_FALSE(table.AddSupported(camera));
  EXPECT_FALSE(table.AddSkipped(camera, "FOV"));
}

TEST(PoseModelCameraTableTest, EmptySizeIsRejectedOnlyForSupportedCameras) {
  PoseModelCameraTable table;
  domain::frame::SparseCamera camera = MakeCamera(1);
  camera.set_width(0);
  EXPECT_FALSE(table.AddSupported(camera));
  EXPECT_TRUE(table.AddSkipped(camera, "FOV"));
}

}  // namespace phase::core::io
