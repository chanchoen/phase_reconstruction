#include "core/geometry/structure_from_motion/relative_pose_calculator_with_ransac.h"

#include <gtest/gtest.h>

#include <optional>

#include "core/geometry/structure_from_motion/normalized_keypoint_calculator.h"
#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

using Points = RelativePoseCalculatorWithRansac::Points;

static Points Normalized(const test_support::SyntheticSfmScene& scene, std::size_t image) {
  return *NormalizedKeypointCalculator::Run(scene.graph.cameras()[0],
                                            scene.graph.images()[image].keypoints());
}

TEST(RelativePoseTest, StartsAsTheIdentityWithoutInliers) {
  const RelativePose pose;
  EXPECT_TRUE(pose.rotation_second_from_first().isIdentity());
  EXPECT_TRUE(pose.translation_second_from_first().isZero());
  EXPECT_TRUE(pose.is_inlier().empty());
  EXPECT_EQ(pose.inlier_count(), 0u);
}

TEST(RelativePoseTest, KeepsTheFieldsItIsGiven) {
  RelativePose pose;
  pose.set_rotation_second_from_first(Eigen::Matrix3d::Constant(2.0));
  pose.set_translation_second_from_first(Eigen::Vector3d::UnitZ());
  pose.set_is_inlier({1, 0});
  pose.set_inlier_count(1);
  EXPECT_EQ(pose.rotation_second_from_first()(1, 1), 2.0);
  EXPECT_EQ(pose.translation_second_from_first(), Eigen::Vector3d::UnitZ());
  EXPECT_EQ(pose.is_inlier().size(), 2u);
  EXPECT_EQ(pose.inlier_count(), 1u);
}

TEST(RelativePoseCalculatorWithRansacTest, RecoversRotationAndTranslationDirection) {
  test_support::SyntheticSfmSceneOptions options;
  options.noise_pixels = 0.02;
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene(options);
  const std::optional<RelativePose> pose =
      RelativePoseCalculatorWithRansac::Run(Normalized(scene, 0), Normalized(scene, 3), 1);

  ASSERT_TRUE(pose.has_value());
  const domain::sfm::ViewGraphPair& truth = scene.graph.pairs()[2];
  ASSERT_EQ(truth.second_image(), 3u);
  EXPECT_LT(test_support::RotationAngle(truth.rotation_second_from_first().transpose() *
                                        pose->rotation_second_from_first()),
            2e-3);
  EXPECT_GT(pose->translation_second_from_first().dot(truth.translation_second_from_first()),
            0.9999);
  EXPECT_EQ(pose->inlier_count(), 60u);
}

TEST(RelativePoseCalculatorWithRansacTest, MarksWrongMatchesAsOutliers) {
  const test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  const Points first = Normalized(scene, 1);
  Points second = Normalized(scene, 4);
  for (Eigen::Index point = 0; point < 12; ++point) {
    second.row(point) = second.row(point + 20) + Eigen::RowVector2d(0.05, -0.08);
  }
  const std::optional<RelativePose> pose = RelativePoseCalculatorWithRansac::Run(first, second, 3);

  ASSERT_TRUE(pose.has_value());
  EXPECT_EQ(pose->inlier_count(), 48u);
  for (std::size_t point = 0; point < 12; ++point) {
    EXPECT_EQ(pose->is_inlier()[point], 0u);
  }
}

TEST(RelativePoseCalculatorWithRansacTest, ReturnsNothingForFewerThanFivePoints) {
  const Points points = Points::Random(4, 2);
  EXPECT_FALSE(RelativePoseCalculatorWithRansac::Run(points, points, 1).has_value());
  EXPECT_FALSE(RelativePoseCalculatorWithRansac::Run(Points::Random(6, 2), Points::Random(7, 2), 1)
                   .has_value());
}

}  // namespace phase::core::geometry
