#include "test_support/cpu_reference/global_positioning_solver_with_cpu_reference.h"

#include <gtest/gtest.h>

#include <random>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::infrastructure::sfm {

static domain::sfm::SfmReconstruction RandomStart(const test_support::SyntheticSfmScene& scene) {
  domain::sfm::SfmReconstruction reconstruction = test_support::MakeSyntheticReconstruction(scene);
  std::mt19937 generator(11);
  std::uniform_real_distribution<double> unit(-1.0, 1.0);
  for (Eigen::Index image = 0; image < reconstruction.translations_camera_from_world().rows();
       ++image) {
    const Eigen::Vector3d center(100.0 * unit(generator), 100.0 * unit(generator),
                                 100.0 * unit(generator));
    reconstruction.translations_camera_from_world().row(image) =
        (-reconstruction.rotations_camera_from_world()[static_cast<std::size_t>(image)] * center)
            .transpose();
  }
  for (Eigen::Index point = 0; point < reconstruction.point_positions().rows(); ++point) {
    reconstruction.point_positions().row(point) = Eigen::RowVector3d(
        100.0 * unit(generator), 100.0 * unit(generator), 100.0 * unit(generator));
  }
  return reconstruction;
}

static Eigen::Vector3d Center(const domain::sfm::SfmReconstruction& reconstruction,
                              std::size_t image) {
  return -reconstruction.rotations_camera_from_world()[image].transpose() *
         reconstruction.translations_camera_from_world()
             .row(static_cast<Eigen::Index>(image))
             .transpose();
}

static double LargestShapeError(const domain::sfm::SfmReconstruction& solved,
                                const domain::sfm::SfmReconstruction& truth) {
  const double scale =
      (Center(truth, 0) - Center(truth, 7)).norm() / (Center(solved, 0) - Center(solved, 7)).norm();
  double largest = 0.0;
  for (std::size_t image = 1; image < 7; ++image) {
    const double expected = (Center(truth, 0) - Center(truth, image)).norm();
    const double actual = scale * (Center(solved, 0) - Center(solved, image)).norm();
    largest = std::max(largest, std::abs(actual - expected) / expected);
  }
  return largest;
}

TEST(GlobalPositioningSolverWithCpuReferenceTest, PlacesCamerasAndPointsFromARandomStart) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  const domain::sfm::SfmReconstruction truth = test_support::MakeSyntheticReconstruction(scene);
  GlobalPositioningSolverWithCpuReference solver;

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(RandomStart(scene), {});

  EXPECT_LT(optimized.final_cost(), 1e-9 * optimized.initial_cost());
  EXPECT_LT(LargestShapeError(optimized.reconstruction(), truth), 1e-4);
  EXPECT_GT(optimized.iteration_count(), 0u);
  EXPECT_FALSE(optimized.is_stopped());
}

TEST(GlobalPositioningSolverWithCpuReferenceTest, StopsWhenAsked) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  std::stop_source stop;
  stop.request_stop();
  GlobalPositioningSolverWithCpuReference solver;

  const domain::sfm::OptimizedReconstruction optimized =
      solver.Run(RandomStart(scene), stop.get_token());

  EXPECT_TRUE(optimized.is_stopped());
  EXPECT_EQ(optimized.iteration_count(), 0u);
}

}  // namespace phase::infrastructure::sfm
