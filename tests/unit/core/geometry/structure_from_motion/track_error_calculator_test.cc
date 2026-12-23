#include "core/geometry/structure_from_motion/track_error_calculator.h"

#include <gtest/gtest.h>

#include <optional>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

TEST(TrackErrorCalculatorTest, AnExactReconstructionHasNoError) {
  test_support::SyntheticSfmSceneOptions options;
  options.radial_distortion = 0.05;
  const domain::sfm::SfmReconstruction reconstruction =
      test_support::MakeSyntheticReconstruction(test_support::MakeSyntheticSfmScene(options));

  const std::optional<Eigen::VectorXd> errors = TrackErrorCalculator::Run(reconstruction);

  ASSERT_TRUE(errors.has_value());
  ASSERT_EQ(errors->size(), 60);
  EXPECT_LT(errors->maxCoeff(), 1e-3);
}

TEST(TrackErrorCalculatorTest, AMovedPointGetsItsMeanPixelError) {
  domain::sfm::SfmReconstruction reconstruction =
      test_support::MakeSyntheticReconstruction(test_support::MakeSyntheticSfmScene({}));
  reconstruction.point_positions().row(4) += Eigen::RowVector3d(0.05, 0.0, 0.0);

  const std::optional<Eigen::VectorXd> errors = TrackErrorCalculator::Run(reconstruction);

  ASSERT_TRUE(errors.has_value());
  EXPECT_GT((*errors)(4), 1.0);
  EXPECT_LT((*errors)(5), 1e-3);
}

TEST(TrackErrorCalculatorTest, AnUnsupportedCameraModelGivesNoErrors) {
  domain::sfm::SfmReconstruction reconstruction =
      test_support::MakeSyntheticReconstruction(test_support::MakeSyntheticSfmScene({}));
  reconstruction.cameras()[0].set_model(domain::frame::SparseCameraModel::kOpencvFisheye);

  EXPECT_FALSE(TrackErrorCalculator::Run(reconstruction).has_value());
}

}  // namespace phase::core::geometry
