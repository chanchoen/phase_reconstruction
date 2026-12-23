#include "core/io/pose_model/pose_model_binary_reader.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <vector>

#include "pose_model_test_support.h"

namespace phase::core::io {

using test_support::ScopedTempDirectory;
using test_support::TestCamera;
using test_support::TestImage;
using test_support::TestModel;
using test_support::TestPoint;

static TestModel MakeBinaryModel() {
  TestModel model;
  model.cameras = {{1, 1, "PINHOLE", 64, 48, {50.0, 51.0, 32.0, 24.0}},
                   {2, 10, "THIN_PRISM_FISHEYE", 64, 48, std::vector<double>(12, 0.01)}};
  model.images = {{3, {1.0, 0.0, 0.0, 0.0}, {0.5, -0.5, 2.0}, 1, "a.png", {{1.0, 2.0, 0}}}};
  model.points = {{4, {1.0, 2.0, 3.0}, {10, 20, 30}, 0.25, {{3, 0}, {3, 1}}}};
  return model;
}

TEST(PoseModelBinaryReaderTest, ReadsCamerasImagesAndPointRecords) {
  ScopedTempDirectory directory;
  test_support::WriteBinaryModel(directory.path(), MakeBinaryModel());

  const std::optional<ParsedPoseModel> parsed = PoseModelBinaryReader::Run(directory.path());
  ASSERT_TRUE(parsed.has_value());
  EXPECT_TRUE(parsed->camera_table().HasSupportedCamera(1));
  EXPECT_TRUE(parsed->camera_table().HasSkippedCamera(2));
  ASSERT_EQ(parsed->images().size(), 1u);
  EXPECT_EQ(parsed->images()[0].image_id(), 3u);
  EXPECT_EQ(parsed->images()[0].name(), "a.png");
  EXPECT_EQ(parsed->images()[0].translation_camera_from_world()(2), 2.0);
  ASSERT_EQ(parsed->points().size(), 1u);
  EXPECT_EQ(parsed->points()[0].point_id(), 4u);
  EXPECT_EQ(parsed->points()[0].color()[1], 20);
  EXPECT_EQ(parsed->points()[0].track_length(), 2u);
  EXPECT_EQ(parsed->points()[0].track_image_ids(), (std::vector<std::uint32_t>{3, 3}));
}

TEST(PoseModelBinaryReaderTest, EmptyImageNameIsRejected) {
  ScopedTempDirectory directory;
  TestModel model = MakeBinaryModel();
  model.images[0].name = "";
  test_support::WriteBinaryModel(directory.path(), model);

  EXPECT_FALSE(PoseModelBinaryReader::Run(directory.path()).has_value());
}

TEST(PoseModelBinaryReaderTest, TrailingBytesAfterTheLastRecordAreRejected) {
  ScopedTempDirectory directory;
  const TestModel model = MakeBinaryModel();
  test_support::WriteBinaryModel(directory.path(), model);
  test_support::WriteFile(directory.path() / "points3D.bin",
                          test_support::EncodePointsBinary(model.points) + "x");

  EXPECT_FALSE(PoseModelBinaryReader::Run(directory.path()).has_value());
}

TEST(PoseModelBinaryReaderTest, UnknownCameraModelIdIsRejected) {
  ScopedTempDirectory directory;
  TestModel model = MakeBinaryModel();
  model.cameras[1].model_id = 12;
  test_support::WriteBinaryModel(directory.path(), model);

  EXPECT_FALSE(PoseModelBinaryReader::Run(directory.path()).has_value());
}

}  // namespace phase::core::io
