#include "core/geometry/structure_from_motion/track_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

static test_support::SyntheticSfmScene FourImageScene() {
  test_support::SyntheticSfmSceneOptions options;
  options.image_count = 4;
  options.point_count = 5;
  return test_support::MakeSyntheticSfmScene(options);
}

static std::vector<std::uint8_t> AllPairs(const test_support::SyntheticSfmScene& scene) {
  return std::vector<std::uint8_t>(scene.graph.pairs().size(), 1);
}

TEST(TrackCalculatorTest, JoinsMatchedFeaturesIntoOneTrackPerPoint) {
  const test_support::SyntheticSfmScene scene = FourImageScene();
  const domain::sfm::TrackSet tracks =
      TrackCalculator::Run(scene.graph, AllPairs(scene), std::vector<std::uint8_t>(4, 1));

  ASSERT_TRUE(tracks.IsValid());
  ASSERT_EQ(tracks.TrackCount(), 5u);
  EXPECT_EQ(tracks.ObservationCount(), 20u);
  EXPECT_EQ(tracks.image_indices()[5], 1u);
  EXPECT_EQ(tracks.feature_indices()[5], 1u);
  EXPECT_EQ(tracks.positions()(5, 0), scene.graph.images()[1].keypoints()(1, 0));
}

TEST(TrackCalculatorTest, DropsTracksShorterThanThreeImages) {
  test_support::SyntheticSfmScene scene = FourImageScene();
  for (auto& pair : scene.graph.pairs()) {
    if (pair.first_image() != 0 || pair.second_image() != 1) {
      pair.matches().conservativeResize(4, 2);
    }
  }
  EXPECT_EQ(TrackCalculator::Run(scene.graph, AllPairs(scene), std::vector<std::uint8_t>(4, 1))
                .TrackCount(),
            4u);
}

TEST(TrackCalculatorTest, DropsATrackThatJoinsDistantFeaturesOfOneImage) {
  test_support::SyntheticSfmScene scene = FourImageScene();
  scene.graph.pairs()[0].matches()(0, 1) = 1;
  const domain::sfm::TrackSet tracks =
      TrackCalculator::Run(scene.graph, AllPairs(scene), std::vector<std::uint8_t>(4, 1));
  EXPECT_EQ(tracks.TrackCount(), 3u);
}

TEST(TrackCalculatorTest, SkipsPairsOfUnregisteredImagesAndInvalidPairs) {
  const test_support::SyntheticSfmScene scene = FourImageScene();
  const domain::sfm::TrackSet without_image =
      TrackCalculator::Run(scene.graph, AllPairs(scene), std::vector<std::uint8_t>{1, 1, 1, 0});
  ASSERT_EQ(without_image.TrackCount(), 5u);
  EXPECT_EQ(without_image.ObservationCount(), 15u);
  const std::vector<std::uint8_t> no_pairs(scene.graph.pairs().size(), 0);
  EXPECT_EQ(
      TrackCalculator::Run(scene.graph, no_pairs, std::vector<std::uint8_t>(4, 1)).TrackCount(),
      0u);
}

}  // namespace phase::core::geometry
