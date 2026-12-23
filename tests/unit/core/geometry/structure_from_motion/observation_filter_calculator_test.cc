#include "core/geometry/structure_from_motion/observation_filter_calculator.h"

#include <gtest/gtest.h>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

static domain::sfm::SfmReconstruction Truth() {
  return test_support::MakeSyntheticReconstruction(test_support::MakeSyntheticSfmScene({}));
}

TEST(ObservationFilterOptionsTest, KeepsTheFieldsItIsGiven) {
  ObservationFilterOptions options;
  EXPECT_EQ(options.max_angle_degrees(), 0.0);
  EXPECT_EQ(options.min_track_length(), 2u);
  options.set_max_angle_degrees(1.0);
  options.set_max_normalized_error(0.01);
  options.set_min_triangulation_angle_degrees(2.0);
  options.set_min_track_length(3);
  EXPECT_EQ(options.max_angle_degrees(), 1.0);
  EXPECT_EQ(options.max_normalized_error(), 0.01);
  EXPECT_EQ(options.min_triangulation_angle_degrees(), 2.0);
  EXPECT_EQ(options.min_track_length(), 3u);
  EXPECT_EQ(options.min_image_observation_count(), 0u);
  options.set_min_image_observation_count(15);
  EXPECT_EQ(options.min_image_observation_count(), 15u);
}

TEST(ObservationFilterCalculatorTest, UnregistersAnImageLeftWithTooFewObservations) {
  domain::sfm::SfmReconstruction reconstruction = Truth();
  std::size_t shifted_count = 0;
  for (std::size_t observation = 0; observation < reconstruction.tracks().ObservationCount();
       ++observation) {
    if (reconstruction.tracks().image_indices()[observation] == 2 && shifted_count < 50) {
      reconstruction.tracks().positions()(static_cast<Eigen::Index>(observation), 0) += 40.0f;
      ++shifted_count;
    }
  }
  ObservationFilterOptions options;
  options.set_max_normalized_error(0.01);
  options.set_min_image_observation_count(15);
  const domain::sfm::SfmReconstruction filtered =
      *ObservationFilterCalculator::Run(reconstruction, options);

  EXPECT_TRUE(filtered.IsValid());
  EXPECT_EQ(filtered.RegisteredImageCount(), 7u);
  EXPECT_EQ(filtered.is_registered()[2], 0);
  EXPECT_EQ(filtered.PointCount(), 60u);
  EXPECT_EQ(filtered.tracks().ObservationCount(), 480u - 60u);

  options.set_min_image_observation_count(10);
  EXPECT_EQ(ObservationFilterCalculator::Run(reconstruction, options)->RegisteredImageCount(), 8u);
}

TEST(ObservationFilterCalculatorTest, KeepsEveryObservationOfAnExactScene) {
  ObservationFilterOptions options;
  options.set_max_angle_degrees(1.0);
  options.set_max_normalized_error(0.01);
  options.set_min_triangulation_angle_degrees(1.0);
  const domain::sfm::SfmReconstruction filtered =
      *ObservationFilterCalculator::Run(Truth(), options);

  EXPECT_TRUE(filtered.IsValid());
  EXPECT_EQ(filtered.PointCount(), 60u);
  EXPECT_EQ(filtered.tracks().ObservationCount(), 480u);
  EXPECT_EQ(filtered.RegisteredImageCount(), 8u);
}

TEST(ObservationFilterCalculatorTest, DropsObservationsFarFromTheirPointAndShortTracks) {
  domain::sfm::SfmReconstruction reconstruction = Truth();
  reconstruction.tracks().positions()(3, 0) += 40.0f;
  reconstruction.point_positions().row(5) += Eigen::RowVector3d(0.0, 3.0, 0.0);
  ObservationFilterOptions options;
  options.set_max_normalized_error(0.01);
  const domain::sfm::SfmReconstruction filtered =
      *ObservationFilterCalculator::Run(reconstruction, options);

  EXPECT_TRUE(filtered.IsValid());
  EXPECT_EQ(filtered.PointCount(), 59u);
  EXPECT_EQ(filtered.tracks().ObservationCount(), 480u - 8u - 1u);
  EXPECT_EQ(filtered.tracks().track_offsets()[1], 7u);
  EXPECT_EQ(filtered.point_positions().row(5), Truth().point_positions().row(6));
}

TEST(ObservationFilterCalculatorTest, DropsPointsBehindTheCameraWithTheAngleLimit) {
  domain::sfm::SfmReconstruction reconstruction = Truth();
  reconstruction.point_positions().row(2) = Eigen::RowVector3d(0.0, 0.0, -30.0);
  ObservationFilterOptions options;
  options.set_max_angle_degrees(1.0);
  EXPECT_EQ(ObservationFilterCalculator::Run(reconstruction, options)->PointCount(), 59u);
}

TEST(ObservationFilterCalculatorTest, DropsTracksSeenFromOneDirectionOnly) {
  domain::sfm::SfmReconstruction reconstruction = Truth();
  for (std::size_t image = 2; image < 8; ++image) {
    reconstruction.is_registered()[image] = 0;
  }
  reconstruction.rotations_camera_from_world()[1] = reconstruction.rotations_camera_from_world()[0];
  reconstruction.translations_camera_from_world().row(1) =
      reconstruction.translations_camera_from_world().row(0);
  for (Eigen::Index point = 0; point < 60; ++point) {
    reconstruction.tracks().positions().row(8 * point + 1) =
        reconstruction.tracks().positions().row(8 * point);
  }
  ObservationFilterOptions options;
  options.set_min_triangulation_angle_degrees(1.0);
  const domain::sfm::SfmReconstruction filtered =
      *ObservationFilterCalculator::Run(reconstruction, options);

  EXPECT_EQ(filtered.PointCount(), 0u);
  EXPECT_EQ(filtered.RegisteredImageCount(), 0u);
}

TEST(ObservationFilterCalculatorTest, AnUnsupportedCameraModelGivesNoResult) {
  domain::sfm::SfmReconstruction reconstruction = Truth();
  reconstruction.cameras()[0].set_model(domain::frame::SparseCameraModel::kOpencvFisheye);
  ObservationFilterOptions options;
  options.set_max_normalized_error(0.01);
  EXPECT_FALSE(ObservationFilterCalculator::Run(reconstruction, options).has_value());
}

}  // namespace phase::core::geometry
