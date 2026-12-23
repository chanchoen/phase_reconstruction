#include "core/io/pose_model/pose_model_text_reader.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <vector>

#include "pose_model_test_support.h"

namespace phase::core::io {

using test_support::ScopedTempDirectory;
using test_support::TestModel;

static TestModel MakeTextModel() {
  TestModel model;
  model.cameras = {{1, 1, "PINHOLE", 64, 48, {50.0, 51.0, 32.0, 24.0}},
                   {2, 7, "FOV", 64, 48, {50.0, 51.0, 32.0, 24.0, 0.1}}};
  model.images = {{3, {1.0, 0.0, 0.0, 0.0}, {0.5, -0.5, 2.0}, 1, "my frame.png", {}}};
  model.points = {{4, {1.0, 2.0, 3.0}, {10, 20, 30}, 0.25, {{3, 0}}}};
  return model;
}

TEST(PoseModelTextReaderTest, ReadsCamerasImagesAndPointRecords) {
  ScopedTempDirectory directory;
  test_support::WriteTextModel(directory.path(), MakeTextModel());

  const std::optional<ParsedPoseModel> parsed = PoseModelTextReader::Run(directory.path());
  ASSERT_TRUE(parsed.has_value());
  EXPECT_TRUE(parsed->camera_table().HasSupportedCamera(1));
  EXPECT_TRUE(parsed->camera_table().HasSkippedCamera(2));
  ASSERT_EQ(parsed->images().size(), 1u);
  EXPECT_EQ(parsed->images()[0].name(), "my frame.png");
  EXPECT_EQ(parsed->images()[0].translation_camera_from_world()(0), 0.5);
  ASSERT_EQ(parsed->points().size(), 1u);
  EXPECT_EQ(parsed->points()[0].position()[2], 3.0);
  EXPECT_EQ(parsed->points()[0].track_length(), 1u);
  EXPECT_EQ(parsed->points()[0].track_image_ids(), (std::vector<std::uint32_t>{3}));
}

TEST(PoseModelTextReaderTest, SupportedCameraWithWrongParameterCountIsRejected) {
  ScopedTempDirectory directory;
  TestModel model = MakeTextModel();
  model.cameras[0].params.push_back(0.5);
  test_support::WriteTextModel(directory.path(), model);

  EXPECT_FALSE(PoseModelTextReader::Run(directory.path()).has_value());
}

TEST(PoseModelTextReaderTest, ImageWithoutAnObservationLineIsRejected) {
  ScopedTempDirectory directory;
  test_support::WriteTextModel(directory.path(), MakeTextModel());
  test_support::WriteFile(directory.path() / "images.txt", "3 1 0 0 0 0.5 -0.5 2 1 a.png");

  EXPECT_FALSE(PoseModelTextReader::Run(directory.path()).has_value());
}

TEST(PoseModelTextReaderTest, OddTrackColumnsAreRejected) {
  ScopedTempDirectory directory;
  test_support::WriteTextModel(directory.path(), MakeTextModel());
  test_support::WriteFile(directory.path() / "points3D.txt", "4 1 2 3 10 20 30 0.25 3\n");

  EXPECT_FALSE(PoseModelTextReader::Run(directory.path()).has_value());
}

}  // namespace phase::core::io
