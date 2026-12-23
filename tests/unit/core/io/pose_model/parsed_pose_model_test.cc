#include "core/io/pose_model/parsed_pose_model.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <vector>

namespace phase::core::io {

TEST(ParsedPoseModelTest, DefaultModelIsEmptyWithZeroedPoints) {
  const ParsedPoseModel model{};
  EXPECT_TRUE(model.images().empty());
  EXPECT_TRUE(model.points().empty());
  EXPECT_FALSE(model.camera_table().HasSupportedCamera(0));

  const ParsedPoseModel::Point point{};
  EXPECT_EQ(point.point_id(), 0u);
  EXPECT_EQ(point.position()[0], 0.0);
  EXPECT_EQ(point.color()[2], 0);
  EXPECT_EQ(point.error(), 0.0);
  EXPECT_EQ(point.track_length(), 0u);
}

TEST(ParsedPoseModelTest, PointSettersRoundTripEveryField) {
  ParsedPoseModel::Point point;
  point.set_point_id(9);
  point.set_position({1.0, 2.0, 3.0});
  point.set_color({4, 5, 6});
  point.set_error(0.75);
  point.set_track_length(12);
  EXPECT_EQ(point.point_id(), 9u);
  EXPECT_EQ(point.position(), (std::array<double, 3>{1.0, 2.0, 3.0}));
  EXPECT_EQ(point.color(), (std::array<std::uint8_t, 3>{4, 5, 6}));
  EXPECT_EQ(point.error(), 0.75);
  EXPECT_EQ(point.track_length(), 12u);

  point.position()[1] = 8.0;
  point.color()[0] = 7;
  EXPECT_EQ(point.position()[1], 8.0);
  EXPECT_EQ(point.color()[0], 7);
}

TEST(ParsedPoseModelTest, ModelSettersRoundTripEveryField) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(3);
  camera.set_width(64);
  camera.set_height(48);
  PoseModelCameraTable table;
  ASSERT_TRUE(table.AddSupported(camera));
  domain::frame::SparseImage image;
  image.set_image_id(5);
  ParsedPoseModel::Point point;
  point.set_point_id(11);

  ParsedPoseModel model;
  model.set_camera_table(table);
  model.set_images({image});
  model.set_points({point});
  EXPECT_TRUE(model.camera_table().HasSupportedCamera(3));
  ASSERT_EQ(model.images().size(), 1u);
  EXPECT_EQ(model.images()[0].image_id(), 5u);
  ASSERT_EQ(model.points().size(), 1u);
  EXPECT_EQ(model.points()[0].point_id(), 11u);

  model.images().push_back(image);
  model.points().push_back(point);
  camera.set_camera_id(4);
  EXPECT_TRUE(model.camera_table().AddSupported(camera));
  EXPECT_EQ(model.images().size(), 2u);
  EXPECT_EQ(model.points().size(), 2u);
  EXPECT_TRUE(model.camera_table().HasSupportedCamera(4));
}

}  // namespace phase::core::io
