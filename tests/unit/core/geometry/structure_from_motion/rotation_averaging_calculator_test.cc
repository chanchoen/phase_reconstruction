#include "core/geometry/structure_from_motion/rotation_averaging_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

static std::vector<std::uint8_t> AllPairs(const test_support::SyntheticSfmScene& scene) {
  return std::vector<std::uint8_t>(scene.graph.pairs().size(), 1);
}

static std::vector<std::uint8_t> AllImages(std::uint8_t is_registered) {
  return std::vector<std::uint8_t>(8, is_registered);
}

static double LargestErrorAfterAlignment(const std::vector<Eigen::Matrix3d>& rotations,
                                         const test_support::SyntheticSfmScene& scene) {
  const Eigen::Matrix3d alignment = scene.rotations_camera_from_world[0].transpose() * rotations[0];
  double largest = 0.0;
  for (std::size_t image = 0; image < rotations.size(); ++image) {
    largest = std::max(
        largest,
        test_support::RotationAngle(
            (scene.rotations_camera_from_world[image] * alignment).transpose() * rotations[image]));
  }
  return largest;
}

TEST(RotationAveragingCalculatorTest, RecoversRotationsFromExactRelativeRotations) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  const std::vector<Eigen::Matrix3d> rotations =
      RotationAveragingCalculator::Run(scene.graph, AllPairs(scene), AllImages(1));

  ASSERT_EQ(rotations.size(), 8u);
  EXPECT_LT(LargestErrorAfterAlignment(rotations, scene), 1e-9);
}

TEST(RotationAveragingCalculatorTest, IgnoresAFewWrongRelativeRotations) {
  test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  scene.graph.pairs()[3].set_rotation_second_from_first(
      Eigen::AngleAxisd(0.6, Eigen::Vector3d::UnitX()).toRotationMatrix() *
      scene.graph.pairs()[3].rotation_second_from_first());
  scene.graph.pairs()[17].set_rotation_second_from_first(
      Eigen::AngleAxisd(-0.9, Eigen::Vector3d::UnitZ()).toRotationMatrix() *
      scene.graph.pairs()[17].rotation_second_from_first());

  const std::vector<Eigen::Matrix3d> rotations =
      RotationAveragingCalculator::Run(scene.graph, AllPairs(scene), AllImages(1));

  EXPECT_LT(LargestErrorAfterAlignment(rotations, scene), 2e-3);
}

TEST(RotationAveragingCalculatorTest, LeavesUnregisteredImagesAtTheIdentity) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  std::vector<std::uint8_t> is_registered(8, 1);
  is_registered[5] = 0;

  const std::vector<Eigen::Matrix3d> rotations =
      RotationAveragingCalculator::Run(scene.graph, AllPairs(scene), is_registered);

  EXPECT_TRUE(rotations[5].isIdentity());
  EXPECT_LT(test_support::RotationAngle((scene.rotations_camera_from_world[6] *
                                         scene.rotations_camera_from_world[0].transpose())
                                            .transpose() *
                                        rotations[6] * rotations[0].transpose()),
            1e-9);
}

TEST(RotationAveragingCalculatorTest, ReturnsIdentitiesWithoutUsablePairs) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  const std::vector<Eigen::Matrix3d> rotations =
      RotationAveragingCalculator::Run(scene.graph, AllPairs(scene), AllImages(0));

  ASSERT_EQ(rotations.size(), 8u);
  EXPECT_TRUE(rotations[3].isIdentity());
}

}  // namespace phase::core::geometry
