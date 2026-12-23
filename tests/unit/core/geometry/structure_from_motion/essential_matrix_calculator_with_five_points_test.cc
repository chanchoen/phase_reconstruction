#include "core/geometry/structure_from_motion/essential_matrix_calculator_with_five_points.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

using Points = EssentialMatrixCalculatorWithFivePoints::Points;

static Points NormalizedPoints(const test_support::SyntheticSfmScene& scene, std::size_t image) {
  Points points;
  for (Eigen::Index point = 0; point < points.rows(); ++point) {
    const Eigen::Vector3d in_camera =
        scene.rotations_camera_from_world[image] * scene.points.row(point).transpose() +
        scene.translations_camera_from_world[image];
    points.row(point) = (in_camera.head<2>() / in_camera(2)).transpose();
  }
  return points;
}

static Eigen::Matrix3d TrueEssential(const test_support::SyntheticSfmScene& scene) {
  const Eigen::Matrix3d rotation =
      scene.rotations_camera_from_world[1] * scene.rotations_camera_from_world[0].transpose();
  const Eigen::Vector3d translation =
      scene.translations_camera_from_world[1] - rotation * scene.translations_camera_from_world[0];
  const Eigen::Matrix3d essential = test_support::SyntheticCrossMatrix(translation) * rotation;
  return essential / essential.norm();
}

TEST(EssentialMatrixCalculatorWithFivePointsTest, FindsTheEssentialMatrixOfTwoViews) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  const std::vector<Eigen::Matrix3d> solutions = EssentialMatrixCalculatorWithFivePoints::Run(
      NormalizedPoints(scene, 0), NormalizedPoints(scene, 1));

  ASSERT_FALSE(solutions.empty());
  EXPECT_LE(solutions.size(), 10u);
  const Eigen::Matrix3d expected = TrueEssential(scene);
  double closest = 1.0;
  for (const auto& solution : solutions) {
    closest = std::min({closest, (solution - expected).norm(), (solution + expected).norm()});
  }
  EXPECT_LT(closest, 1e-8);
}

TEST(EssentialMatrixCalculatorWithFivePointsTest, EverySolutionSatisfiesTheFivePoints) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  const Points first = NormalizedPoints(scene, 2);
  const Points second = NormalizedPoints(scene, 5);

  for (const auto& solution : EssentialMatrixCalculatorWithFivePoints::Run(first, second)) {
    EXPECT_NEAR(solution.norm(), 1.0, 1e-12);
    EXPECT_NEAR(solution.determinant(), 0.0, 1e-9);
    for (Eigen::Index point = 0; point < first.rows(); ++point) {
      const Eigen::Vector3d a(first(point, 0), first(point, 1), 1.0);
      const Eigen::Vector3d b(second(point, 0), second(point, 1), 1.0);
      EXPECT_NEAR(b.dot(solution * a), 0.0, 1e-9);
    }
  }
}

TEST(EssentialMatrixCalculatorWithFivePointsTest, ReturnsNothingForCoincidentPoints) {
  const Points zero = Points::Zero();
  EXPECT_TRUE(EssentialMatrixCalculatorWithFivePoints::Run(zero, zero).empty());
}

}  // namespace phase::core::geometry
