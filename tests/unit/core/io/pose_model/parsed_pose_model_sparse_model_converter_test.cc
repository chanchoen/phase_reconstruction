#include "core/io/pose_model/parsed_pose_model_sparse_model_converter.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

namespace phase::core::io {

static domain::frame::SparseCamera MakeCamera(std::uint32_t camera_id) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(camera_id);
  camera.set_width(64);
  camera.set_height(48);
  camera.set_params({50.0, 50.0, 32.0, 24.0});
  return camera;
}

static domain::frame::SparseImage MakeImage(std::uint32_t image_id, std::uint32_t camera_id) {
  domain::frame::SparseImage image;
  image.set_image_id(image_id);
  image.set_camera_id(camera_id);
  image.set_name("frame.png");
  return image;
}

static ParsedPoseModel MakeParsedModel() {
  ParsedPoseModel parsed;
  parsed.camera_table().AddSupported(MakeCamera(1));
  parsed.camera_table().AddSkipped(MakeCamera(2), "FOV");
  parsed.set_images({MakeImage(10, 1), MakeImage(11, 2)});
  ParsedPoseModel::Point point;
  point.set_point_id(7);
  point.set_position({1.0, 2.0, 3.0});
  point.set_color({4, 5, 6});
  point.set_error(0.5);
  point.set_track_length(3);
  point.set_track_image_ids({10, 11, 10});
  parsed.points().push_back(point);
  return parsed;
}

TEST(ParsedPoseModelSparseModelConverterTest, SplitsImagesByCameraAndCopiesPointColumns) {
  ParsedPoseModel parsed = MakeParsedModel();
  const std::shared_ptr<domain::frame::SparseModel> model =
      ParsedPoseModelSparseModelConverter::Run(&parsed);
  ASSERT_NE(model, nullptr);
  ASSERT_EQ(model->images().size(), 1u);
  EXPECT_EQ(model->images()[0].image_id(), 10u);
  ASSERT_EQ(model->skipped_images().size(), 1u);
  EXPECT_EQ(model->skipped_image_ids(), std::vector<std::uint32_t>{11});
  EXPECT_EQ(model->cameras().size(), 1u);
  EXPECT_EQ(model->skipped_camera_models().at(2), "FOV");
  ASSERT_EQ(model->point_positions().rows(), 1);
  EXPECT_EQ(model->point_ids()[0], 7u);
  EXPECT_EQ(model->point_positions()(0, 2), 3.0f);
  EXPECT_EQ(model->point_colors()(0, 1), 5);
  EXPECT_EQ(model->point_errors()(0), 0.5f);
  EXPECT_EQ(model->point_track_lengths()(0), 3);
  EXPECT_EQ(model->point_track_image_ids(), (std::vector<std::uint32_t>{10, 11, 10}));
}

TEST(ParsedPoseModelSparseModelConverterTest, ATrackWithoutAllItsImageIdsIsRejected) {
  ParsedPoseModel parsed = MakeParsedModel();
  parsed.points()[0].set_track_image_ids({10, 11});
  EXPECT_EQ(ParsedPoseModelSparseModelConverter::Run(&parsed), nullptr);
}

TEST(ParsedPoseModelSparseModelConverterTest, DuplicateImageIdsAndUnknownCamerasAreRejected) {
  ParsedPoseModel duplicate = MakeParsedModel();
  duplicate.images().push_back(MakeImage(10, 1));
  EXPECT_EQ(ParsedPoseModelSparseModelConverter::Run(&duplicate), nullptr);

  ParsedPoseModel unknown = MakeParsedModel();
  unknown.images().push_back(MakeImage(12, 9));
  EXPECT_EQ(ParsedPoseModelSparseModelConverter::Run(&unknown), nullptr);
}

TEST(ParsedPoseModelSparseModelConverterTest, OversizedTracksAndNonFinitePointsAreRejected) {
  ParsedPoseModel oversized = MakeParsedModel();
  oversized.points()[0].set_track_length(
      static_cast<std::uint64_t>(std::numeric_limits<int>::max()) + 1);
  EXPECT_EQ(ParsedPoseModelSparseModelConverter::Run(&oversized), nullptr);

  ParsedPoseModel non_finite = MakeParsedModel();
  non_finite.points()[0].position()[0] = std::numeric_limits<double>::quiet_NaN();
  EXPECT_EQ(ParsedPoseModelSparseModelConverter::Run(&non_finite), nullptr);
}

}  // namespace phase::core::io
