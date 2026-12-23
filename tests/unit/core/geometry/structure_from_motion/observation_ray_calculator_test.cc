#include "core/geometry/structure_from_motion/observation_ray_calculator.h"

#include <gtest/gtest.h>

#include <optional>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

TEST(ObservationRayCalculatorTest, NormalizesEveryObservationWithItsCamera) {
  test_support::SyntheticSfmSceneOptions options;
  options.radial_distortion = 0.05;
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene(options);
  const domain::sfm::SfmReconstruction reconstruction =
      test_support::MakeSyntheticReconstruction(scene);

  const std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> rays =
      ObservationRayCalculator::Run(reconstruction);

  ASSERT_TRUE(rays.has_value());
  ASSERT_EQ(rays->rows(), 480);
  const Eigen::Index observation = 8 * 7 + 3;
  const Eigen::Vector3d in_camera =
      scene.rotations_camera_from_world[3] * scene.points.row(7).transpose() +
      scene.translations_camera_from_world[3];
  EXPECT_NEAR((*rays)(observation, 0), in_camera(0) / in_camera(2), 1e-6);
  EXPECT_NEAR((*rays)(observation, 1), in_camera(1) / in_camera(2), 1e-6);
}

TEST(ObservationRayCalculatorTest, ReturnsNothingForAnUnsupportedCameraModel) {
  domain::sfm::SfmReconstruction reconstruction =
      test_support::MakeSyntheticReconstruction(test_support::MakeSyntheticSfmScene({}));
  reconstruction.cameras()[0].set_model(domain::frame::SparseCameraModel::kOpencvFisheye);
  EXPECT_FALSE(ObservationRayCalculator::Run(reconstruction).has_value());
}

}  // namespace phase::core::geometry
