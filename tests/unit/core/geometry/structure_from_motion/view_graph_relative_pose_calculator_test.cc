#include "core/geometry/structure_from_motion/view_graph_relative_pose_calculator.h"

#include <gtest/gtest.h>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

static test_support::SyntheticSfmScene SceneWithoutPoses() {
  test_support::SyntheticSfmSceneOptions options;
  options.radial_distortion = 0.05;
  test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene(options);
  for (auto& pair : scene.graph.pairs()) {
    pair.set_rotation_second_from_first(Eigen::Matrix3d::Identity());
    pair.set_translation_second_from_first(Eigen::Vector3d::Zero());
  }
  return scene;
}

TEST(ViewGraphRelativePoseCalculatorTest, EstimatesThePoseOfEveryPair) {
  test_support::SyntheticSfmScene scene = SceneWithoutPoses();
  const test_support::SyntheticSfmScene truth = test_support::MakeSyntheticSfmScene({});

  scene.graph.pairs() = ViewGraphRelativePoseCalculator::Run(scene.graph);

  for (std::size_t pair = 0; pair < scene.graph.pairs().size(); ++pair) {
    ASSERT_TRUE(scene.graph.pairs()[pair].is_valid());
    EXPECT_LT(test_support::RotationAngle(
                  truth.graph.pairs()[pair].rotation_second_from_first().transpose() *
                  scene.graph.pairs()[pair].rotation_second_from_first()),
              1e-3);
    EXPECT_EQ(scene.graph.pairs()[pair].MatchCount(), 60u);
  }
}

TEST(ViewGraphRelativePoseCalculatorTest, RejectsPairsWithFewMatchesOrADegenerateConfiguration) {
  test_support::SyntheticSfmScene scene = SceneWithoutPoses();
  scene.graph.pairs()[0].matches().conservativeResize(20, 2);
  scene.graph.pairs()[1].set_configuration(domain::sfm::TwoViewConfiguration::kDegenerate);

  scene.graph.pairs() = ViewGraphRelativePoseCalculator::Run(scene.graph);

  EXPECT_FALSE(scene.graph.pairs()[0].is_valid());
  EXPECT_FALSE(scene.graph.pairs()[1].is_valid());
  EXPECT_TRUE(scene.graph.pairs()[2].is_valid());
}

TEST(ViewGraphRelativePoseCalculatorTest, KeepsOnlyInlierMatches) {
  test_support::SyntheticSfmScene scene = SceneWithoutPoses();
  for (Eigen::Index match = 0; match < 10; ++match) {
    scene.graph.pairs()[0].matches()(match, 1) = static_cast<std::uint32_t>(match + 30);
  }

  scene.graph.pairs() = ViewGraphRelativePoseCalculator::Run(scene.graph);

  ASSERT_TRUE(scene.graph.pairs()[0].is_valid());
  EXPECT_EQ(scene.graph.pairs()[0].MatchCount(), 50u);
  EXPECT_EQ(scene.graph.pairs()[0].matches()(0, 0), 10u);
}

}  // namespace phase::core::geometry
