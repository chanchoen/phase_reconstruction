#include "core/geometry/structure_from_motion/view_graph_rotation_calculator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

TEST(ViewGraphRotationsTest, KeepsTheFieldsItIsGiven) {
  ViewGraphRotations rotations;
  EXPECT_TRUE(rotations.rotations_camera_from_world().empty());
  rotations.set_rotations_camera_from_world({Eigen::Matrix3d::Identity()});
  rotations.set_is_registered({1});
  rotations.set_is_valid_pair({0, 1});
  EXPECT_EQ(rotations.rotations_camera_from_world().size(), 1u);
  EXPECT_EQ(rotations.is_registered()[0], 1u);
  EXPECT_EQ(rotations.is_valid_pair(), (std::vector<std::uint8_t>{0, 1}));
}

TEST(ViewGraphRotationCalculatorTest, RegistersEveryImageOfAConnectedGraph) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  const ViewGraphRotations rotations = ViewGraphRotationCalculator::Run(scene.graph);

  EXPECT_EQ(rotations.is_registered(), std::vector<std::uint8_t>(8, 1));
  EXPECT_LT(test_support::RotationAngle((scene.rotations_camera_from_world[5] *
                                         scene.rotations_camera_from_world[1].transpose())
                                            .transpose() *
                                        rotations.rotations_camera_from_world()[5] *
                                        rotations.rotations_camera_from_world()[1].transpose()),
            1e-9);
}

TEST(ViewGraphRotationCalculatorTest, RejectsPairsThatDisagreeWithTheAveragedRotations) {
  test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  scene.graph.pairs()[4].set_rotation_second_from_first(
      Eigen::AngleAxisd(0.7, Eigen::Vector3d::UnitY()).toRotationMatrix() *
      scene.graph.pairs()[4].rotation_second_from_first());

  const ViewGraphRotations rotations = ViewGraphRotationCalculator::Run(scene.graph);

  EXPECT_EQ(rotations.is_valid_pair()[4], 0u);
  EXPECT_EQ(std::count(rotations.is_valid_pair().begin(), rotations.is_valid_pair().end(), 1), 27);
}

TEST(ViewGraphRotationCalculatorTest, DropsImagesOutsideTheLargestComponent) {
  test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  for (auto& pair : scene.graph.pairs()) {
    if (pair.first_image() == 7 || pair.second_image() == 7) {
      pair.set_is_valid(false);
    }
  }
  const ViewGraphRotations rotations = ViewGraphRotationCalculator::Run(scene.graph);

  EXPECT_EQ(rotations.is_registered()[7], 0u);
  EXPECT_EQ(rotations.is_registered()[6], 1u);
}

}  // namespace phase::core::geometry
