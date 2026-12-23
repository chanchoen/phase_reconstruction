#include "test_support/cpu_reference/bundle_adjustment_solver_with_cpu_reference.h"

#include <gtest/gtest.h>

#include <random>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::infrastructure::sfm {

static test_support::SyntheticSfmScene DistortedScene() {
  test_support::SyntheticSfmSceneOptions options;
  options.radial_distortion = 0.05;
  return test_support::MakeSyntheticSfmScene(options);
}

static domain::sfm::SfmReconstruction Perturbed(const test_support::SyntheticSfmScene& scene) {
  domain::sfm::SfmReconstruction reconstruction = test_support::MakeSyntheticReconstruction(scene);
  std::mt19937 generator(5);
  std::uniform_real_distribution<double> unit(-1.0, 1.0);
  for (std::size_t image = 0; image < reconstruction.ImageCount(); ++image) {
    reconstruction.rotations_camera_from_world()[image] =
        Eigen::AngleAxisd(0.02 * unit(generator), Eigen::Vector3d::UnitY()).toRotationMatrix() *
        reconstruction.rotations_camera_from_world()[image];
    reconstruction.translations_camera_from_world().row(static_cast<Eigen::Index>(image)) +=
        0.05 * Eigen::RowVector3d(unit(generator), unit(generator), unit(generator));
  }
  for (Eigen::Index point = 0; point < reconstruction.point_positions().rows(); ++point) {
    reconstruction.point_positions().row(point) +=
        0.05 * Eigen::RowVector3d(unit(generator), unit(generator), unit(generator));
  }
  reconstruction.cameras()[0].params()[0] = 540.0;
  reconstruction.cameras()[0].params()[3] = 0.0;
  return reconstruction;
}

TEST(BundleAdjustmentSolverWithCpuReferenceTest, RemovesTheReprojectionErrorOfAPerturbedScene) {
  const test_support::SyntheticSfmScene scene = DistortedScene();
  BundleAdjustmentSolverWithCpuReference solver;

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(Perturbed(scene), {});

  EXPECT_GT(optimized.initial_cost(), 1.0);
  EXPECT_LT(optimized.final_cost(), 1e-6);
  EXPECT_NEAR(optimized.reconstruction().cameras()[0].params()[0], 500.0, 1e-3);
  EXPECT_NEAR(optimized.reconstruction().cameras()[0].params()[3], 0.05, 1e-5);
  EXPECT_EQ(optimized.reconstruction().cameras()[0].params()[1], 320.0);
}

TEST(BundleAdjustmentSolverWithCpuReferenceTest, LeavesUnregisteredImagesUntouched) {
  const test_support::SyntheticSfmScene scene = DistortedScene();
  domain::sfm::SfmReconstruction start = Perturbed(scene);
  start.is_registered()[2] = 0;
  const Eigen::Matrix3d rotation = start.rotations_camera_from_world()[2];
  BundleAdjustmentSolverWithCpuReference solver;

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(start, {});

  EXPECT_EQ(optimized.reconstruction().rotations_camera_from_world()[2], rotation);
  EXPECT_LT(optimized.final_cost(), 1e-6);
}

TEST(BundleAdjustmentSolverWithCpuReferenceTest, RejectsAnUnsupportedCameraModel) {
  const test_support::SyntheticSfmScene scene = DistortedScene();
  domain::sfm::SfmReconstruction start = Perturbed(scene);
  start.cameras()[0].set_model(domain::frame::SparseCameraModel::kOpencvFisheye);
  BundleAdjustmentSolverWithCpuReference solver;

  EXPECT_THROW(solver.Run(start, {}), std::invalid_argument);
}

}  // namespace phase::infrastructure::sfm
