#include "core/io/pose_model/pose_model_binary_writer.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>

#include "core/io/pose_model/pose_model_binary_reader.h"
#include "core/io/pose_model/pose_model_binary_stream.h"
#include "core/io/pose_model/pose_model_format_constants.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

using test_support::ScopedTempDirectory;

static domain::sfm::SfmReconstruction ThreeImageReconstruction() {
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
  reconstruction.tracks().set_image_indices({0, 1, 2, 0, 1, 0, 2});
  reconstruction.tracks().set_feature_indices({0, 0, 0, 1, 1, 2, 2});
  reconstruction.tracks().positions().resize(7, 2);
  reconstruction.tracks().positions() << 1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 4.5f, 5.0f, 5.5f,
      6.0f, 6.5f, 7.0f, 7.5f;
  reconstruction.tracks().set_track_offsets({0, 3, 5, 7});
  return reconstruction;
}

TEST(PoseModelBinaryWriterTest, WritesRegisteredImagesAndTheirPoints) {
  const ScopedTempDirectory directory;
  ASSERT_TRUE(PoseModelBinaryWriter::Run(ThreeImageReconstruction(), directory.path()));

  const std::optional<ParsedPoseModel> parsed = PoseModelBinaryReader::Run(directory.path());
  ASSERT_TRUE(parsed.has_value());
  EXPECT_TRUE(parsed->camera_table().HasSupportedCamera(4));
  ASSERT_EQ(parsed->images().size(), 2u);
  EXPECT_EQ(parsed->images()[0].image_id(), 11u);
  EXPECT_EQ(parsed->images()[1].image_id(), 13u);
  EXPECT_EQ(parsed->images()[1].name(), "c.jpg");
  EXPECT_EQ(parsed->images()[1].camera_id(), 4u);
  EXPECT_NEAR(parsed->images()[1].quaternion_camera_from_world()(0), std::cos(0.25), 1e-12);
  EXPECT_NEAR(parsed->images()[1].quaternion_camera_from_world()(2), std::sin(0.25), 1e-12);
  EXPECT_EQ(parsed->images()[1].translation_camera_from_world(), Eigen::Vector3d(1.0, 2.0, 3.0));
  ASSERT_EQ(parsed->points().size(), 2u);
  EXPECT_EQ(parsed->points()[0].point_id(), 1u);
  EXPECT_EQ(parsed->points()[0].track_length(), 2u);
  EXPECT_EQ(parsed->points()[1].point_id(), 3u);
  EXPECT_EQ(parsed->points()[1].position()[2], 9.0);
}

TEST(PoseModelBinaryWriterTest, WritesPointColorsAndErrorsWhenTheReconstructionHasThem) {
  const ScopedTempDirectory directory;
  domain::sfm::SfmReconstruction reconstruction = ThreeImageReconstruction();
  ASSERT_TRUE(PoseModelBinaryWriter::Run(reconstruction, directory.path() / "plain"));
  reconstruction.point_colors().resize(3, 3);
  reconstruction.point_colors() << 10, 20, 30, 40, 50, 60, 70, 80, 90;
  reconstruction.point_errors() = Eigen::Vector3d(0.25, 0.5, 0.75);
  ASSERT_TRUE(PoseModelBinaryWriter::Run(reconstruction, directory.path() / "colored"));

  const std::optional<ParsedPoseModel> plain =
      PoseModelBinaryReader::Run(directory.path() / "plain");
  const std::optional<ParsedPoseModel> colored =
      PoseModelBinaryReader::Run(directory.path() / "colored");
  ASSERT_TRUE(plain.has_value());
  ASSERT_TRUE(colored.has_value());
  EXPECT_EQ(plain->points()[0].color()[0], 128);
  EXPECT_EQ(plain->points()[0].error(), 0.0);
  ASSERT_EQ(colored->points().size(), 2u);
  EXPECT_EQ(colored->points()[0].color()[1], 20);
  EXPECT_EQ(colored->points()[1].color()[2], 90);
  EXPECT_EQ(colored->points()[1].error(), 0.75);
}

TEST(PoseModelBinaryWriterTest, PointsEachTrackElementAtItsObservationSlot) {
  const ScopedTempDirectory directory;
  ASSERT_TRUE(PoseModelBinaryWriter::Run(ThreeImageReconstruction(), directory.path()));

  std::optional<PoseModelBinaryStream> images =
      PoseModelBinaryStream::Open(directory.path() / PoseModelFormatConstants::kImagesBinaryFile_);
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images->ReadUnsigned<std::uint64_t>(), 2u);
  ASSERT_TRUE(images->Skip(sizeof(std::uint32_t) + 7 * sizeof(double) + sizeof(std::uint32_t)));
  ASSERT_EQ(images->ReadNullTerminatedText(), "a.jpg");
  ASSERT_EQ(images->ReadUnsigned<std::uint64_t>(), 2u);
  EXPECT_EQ(images->ReadDouble(), 1.0);
  EXPECT_EQ(images->ReadDouble(), 1.5);
  EXPECT_EQ(images->ReadUnsigned<std::uint64_t>(), 1u);
  EXPECT_EQ(images->ReadDouble(), 6.0);
  EXPECT_EQ(images->ReadDouble(), 6.5);
  EXPECT_EQ(images->ReadUnsigned<std::uint64_t>(), 3u);

  std::optional<PoseModelBinaryStream> points =
      PoseModelBinaryStream::Open(directory.path() / PoseModelFormatConstants::kPointsBinaryFile_);
  ASSERT_TRUE(points.has_value());
  ASSERT_EQ(points->ReadUnsigned<std::uint64_t>(), 2u);
  ASSERT_TRUE(points->Skip(sizeof(std::uint64_t) + 3 * sizeof(double) + 3 + sizeof(double)));
  ASSERT_EQ(points->ReadUnsigned<std::uint64_t>(), 2u);
  EXPECT_EQ(points->ReadUnsigned<std::uint32_t>(), 11u);
  EXPECT_EQ(points->ReadUnsigned<std::uint32_t>(), 0u);
  EXPECT_EQ(points->ReadUnsigned<std::uint32_t>(), 13u);
  EXPECT_EQ(points->ReadUnsigned<std::uint32_t>(), 0u);
  ASSERT_TRUE(points->Skip(sizeof(std::uint64_t) + 3 * sizeof(double) + 3 + sizeof(double) +
                           sizeof(std::uint64_t)));
  EXPECT_EQ(points->ReadUnsigned<std::uint32_t>(), 11u);
  EXPECT_EQ(points->ReadUnsigned<std::uint32_t>(), 1u);
  EXPECT_EQ(points->ReadUnsigned<std::uint32_t>(), 13u);
  EXPECT_EQ(points->ReadUnsigned<std::uint32_t>(), 1u);
  EXPECT_TRUE(points->IsExhausted());
}

TEST(PoseModelBinaryWriterTest, RejectsAnInvalidReconstruction) {
  const ScopedTempDirectory directory;
  domain::sfm::SfmReconstruction reconstruction = ThreeImageReconstruction();
  reconstruction.is_registered().pop_back();
  EXPECT_FALSE(PoseModelBinaryWriter::Run(reconstruction, directory.path()));
}

}  // namespace phase::core::io
