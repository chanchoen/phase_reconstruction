#include "core/io/pose_model/sfm_reconstruction_pose_model_converter.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>

#include "core/io/pose_model/parsed_pose_model_sparse_model_converter.h"
#include "core/io/pose_model/pose_model_binary_writer.h"
#include "core/io/pose_model/pose_model_reader.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

static domain::sfm::SfmReconstruction ColoredThreeImageReconstruction() {
  domain::sfm::SfmReconstruction reconstruction;
  domain::frame::SparseCamera camera;
  camera.set_camera_id(4);
  camera.set_model(domain::frame::SparseCameraModel::kSimpleRadial);
  camera.set_width(64);
  camera.set_height(48);
  camera.set_params({50.0, 32.0, 24.0, 0.01});
  reconstruction.cameras().push_back(camera);
  reconstruction.set_image_ids({11, 12, 13});
  reconstruction.set_image_names({"a.jpg", "b.jpg", "c.jpg"});
  reconstruction.set_image_camera_indices({0, 0, 0});
  reconstruction.set_is_registered({1, 0, 1});
  reconstruction.rotations_camera_from_world().assign(3, Eigen::Matrix3d::Identity());
  reconstruction.rotations_camera_from_world()[2] =
      Eigen::AngleAxisd(0.5, Eigen::Vector3d::UnitY()).toRotationMatrix();
  reconstruction.translations_camera_from_world().setZero(3, 3);
  reconstruction.translations_camera_from_world().row(2) = Eigen::RowVector3d(1.0, 2.0, 3.0);
  reconstruction.point_positions().resize(3, 3);
  reconstruction.point_positions() << 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0;
  reconstruction.point_colors().resize(3, 3);
  reconstruction.point_colors() << 10, 20, 30, 40, 50, 60, 70, 80, 90;
  reconstruction.point_errors() = Eigen::Vector3d(0.25, 0.5, 0.75);
  reconstruction.tracks().set_image_indices({0, 1, 2, 0, 1, 0, 2});
  reconstruction.tracks().set_feature_indices({0, 0, 0, 1, 1, 2, 2});
  reconstruction.tracks().positions().resize(7, 2);
  reconstruction.tracks().positions() << 1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 4.5f, 5.0f, 5.5f,
      6.0f, 6.5f, 7.0f, 7.5f;
  reconstruction.tracks().set_track_offsets({0, 3, 5, 7});
  return reconstruction;
}

TEST(SfmReconstructionPoseModelConverterTest, GivesTheModelThatWritingAndReadingTheFilesGives) {
  const test_support::ScopedTempDirectory directory;
  const domain::sfm::SfmReconstruction reconstruction = ColoredThreeImageReconstruction();
  ASSERT_TRUE(PoseModelBinaryWriter::Run(reconstruction, directory.path()));
  const std::shared_ptr<domain::frame::SparseModel> read = PoseModelReader::Run(directory.path());
  std::optional<ParsedPoseModel> parsed = SfmReconstructionPoseModelConverter::Run(reconstruction);
  ASSERT_NE(read, nullptr);
  ASSERT_TRUE(parsed.has_value());
  const std::shared_ptr<domain::frame::SparseModel> converted =
      ParsedPoseModelSparseModelConverter::Run(&*parsed);
  ASSERT_NE(converted, nullptr);

  ASSERT_EQ(converted->images().size(), read->images().size());
  for (std::size_t image = 0; image < read->images().size(); ++image) {
    EXPECT_EQ(converted->images()[image].image_id(), read->images()[image].image_id());
    EXPECT_EQ(converted->images()[image].name(), read->images()[image].name());
    EXPECT_EQ(converted->images()[image].camera_id(), read->images()[image].camera_id());
    EXPECT_EQ(converted->images()[image].quaternion_camera_from_world(),
              read->images()[image].quaternion_camera_from_world());
    EXPECT_EQ(converted->images()[image].translation_camera_from_world(),
              read->images()[image].translation_camera_from_world());
  }
  ASSERT_EQ(converted->cameras().size(), read->cameras().size());
  EXPECT_EQ(converted->cameras().at(4).params(), read->cameras().at(4).params());
  EXPECT_EQ(converted->point_ids(), read->point_ids());
  EXPECT_EQ(converted->point_positions(), read->point_positions());
  EXPECT_EQ(converted->point_colors(), read->point_colors());
  EXPECT_EQ(converted->point_errors(), read->point_errors());
  EXPECT_EQ(converted->point_track_lengths(), read->point_track_lengths());
  EXPECT_EQ(converted->point_track_image_ids(), read->point_track_image_ids());
}

TEST(SfmReconstructionPoseModelConverterTest, KeepsOnlyTracksSeenByTwoRegisteredImages) {
  std::optional<ParsedPoseModel> parsed =
      SfmReconstructionPoseModelConverter::Run(ColoredThreeImageReconstruction());
  ASSERT_TRUE(parsed.has_value());
  ASSERT_EQ(parsed->images().size(), 2u);
  ASSERT_EQ(parsed->points().size(), 2u);
  EXPECT_EQ(parsed->points()[0].point_id(), 1u);
  EXPECT_EQ(parsed->points()[0].track_length(), 2u);
  EXPECT_EQ(parsed->points()[1].point_id(), 3u);
  EXPECT_EQ(parsed->points()[1].color()[2], 90);
}

TEST(SfmReconstructionPoseModelConverterTest, RejectsAnInvalidReconstruction) {
  domain::sfm::SfmReconstruction reconstruction = ColoredThreeImageReconstruction();
  reconstruction.is_registered().pop_back();
  EXPECT_FALSE(SfmReconstructionPoseModelConverter::Run(reconstruction).has_value());
}

}  // namespace phase::core::io
