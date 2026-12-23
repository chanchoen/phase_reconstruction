#include "infrastructure/sfm/vulkan/schur_complement_layout_calculator.h"

#include <gtest/gtest.h>

#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"

namespace phase::infrastructure::sfm {

TEST(SchurComplementLayoutTest, KeepsTheFieldsItIsGiven) {
  SchurComplementLayout layout;
  layout.set_image_of_camera({2});
  layout.set_track_of_point({5});
  layout.set_observation_of_slot({7, 8});
  layout.topology().set_shared_count(1);
  EXPECT_EQ(layout.image_of_camera()[0], 2u);
  EXPECT_EQ(layout.track_of_point()[0], 5u);
  EXPECT_EQ(layout.observation_of_slot()[1], 8u);
  EXPECT_EQ(layout.topology().shared_count(), 1u);
}

TEST(SchurComplementLayoutCalculatorTest, NumbersRegisteredImagesAndTheirObservations) {
  domain::sfm::SfmReconstruction reconstruction = phase::test_support::MakeSyntheticReconstruction(
      phase::test_support::MakeSyntheticSfmScene({}));
  reconstruction.is_registered()[1] = 0;

  const SchurComplementLayout layout = SchurComplementLayoutCalculator::Run(reconstruction, 2);

  EXPECT_EQ(layout.image_of_camera(), (std::vector<std::size_t>{0, 2, 3, 4, 5, 6, 7}));
  EXPECT_EQ(layout.topology().CameraCount(), 7u);
  EXPECT_EQ(layout.topology().PointCount(), 60u);
  EXPECT_EQ(layout.topology().ObservationCount(), 420u);
  EXPECT_EQ(layout.topology().observation_cameras()[1], 1u);
  EXPECT_EQ(layout.observation_of_slot()[1], 2u);
  EXPECT_EQ(layout.topology().point_offsets()[2], 14u);
  EXPECT_EQ(layout.topology().shared_count(), 1u);
}

TEST(SchurComplementLayoutCalculatorTest, DropsTracksBelowTheMinimumLength) {
  domain::sfm::SfmReconstruction reconstruction = phase::test_support::MakeSyntheticReconstruction(
      phase::test_support::MakeSyntheticSfmScene({}));
  for (std::size_t image = 2; image < 8; ++image) {
    reconstruction.is_registered()[image] = 0;
  }
  EXPECT_EQ(SchurComplementLayoutCalculator::Run(reconstruction, 2).topology().PointCount(), 60u);
  EXPECT_EQ(SchurComplementLayoutCalculator::Run(reconstruction, 3).topology().PointCount(), 0u);
}

}  // namespace phase::infrastructure::sfm
