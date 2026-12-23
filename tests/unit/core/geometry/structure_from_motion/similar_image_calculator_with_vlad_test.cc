#include "core/geometry/structure_from_motion/similar_image_calculator_with_vlad.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <random>
#include <vector>

namespace phase::core::geometry {

static domain::sfm::ImageFeatures SceneFeatures(std::uint32_t scene_seed, std::uint32_t noise_seed,
                                                Eigen::Index count) {
  std::mt19937 scene(scene_seed);
  std::mt19937 noise(noise_seed);
  std::uniform_int_distribution<int> code(0, 120);
  std::uniform_int_distribution<int> jitter(-3, 3);
  domain::sfm::ImageFeatures features;
  features.keypoints().setZero(count, 4);
  features.descriptors().resize(count, domain::sfm::ImageFeatures::kDescriptorSize_);
  for (Eigen::Index row = 0; row < count; ++row) {
    for (Eigen::Index element = 0; element < features.descriptors().cols(); ++element) {
      features.descriptors()(row, element) =
          static_cast<std::uint8_t>(std::clamp(code(scene) + jitter(noise), 0, 255));
    }
  }
  return features;
}

TEST(SimilarImageCalculatorWithVladTest, RanksImagesOfTheSameSceneFirst) {
  std::vector<domain::sfm::ImageFeatures> features;
  for (std::uint32_t image = 0; image < 9; ++image) {
    features.push_back(SceneFeatures(1 + image / 3, 100 + image, 80));
  }
  const std::vector<std::vector<std::size_t>> similar =
      SimilarImageCalculatorWithVlad::Run(features, {0, 4, 8}, 2);

  ASSERT_EQ(similar.size(), 3u);
  ASSERT_EQ(similar[0].size(), 2u);
  EXPECT_EQ((std::vector<std::size_t>{std::min(similar[0][0], similar[0][1]),
                                      std::max(similar[0][0], similar[0][1])}),
            (std::vector<std::size_t>{1, 2}));
  EXPECT_EQ((std::vector<std::size_t>{std::min(similar[1][0], similar[1][1]),
                                      std::max(similar[1][0], similar[1][1])}),
            (std::vector<std::size_t>{3, 5}));
  EXPECT_EQ((std::vector<std::size_t>{std::min(similar[2][0], similar[2][1]),
                                      std::max(similar[2][0], similar[2][1])}),
            (std::vector<std::size_t>{6, 7}));
}

TEST(SimilarImageCalculatorWithVladTest, NeverReturnsTheQueryOrMoreThanTheOtherImages) {
  std::vector<domain::sfm::ImageFeatures> features;
  for (std::uint32_t image = 0; image < 4; ++image) {
    features.push_back(SceneFeatures(7, 200 + image, 40));
  }
  const std::vector<std::vector<std::size_t>> similar =
      SimilarImageCalculatorWithVlad::Run(features, {2, 9}, 10);

  ASSERT_EQ(similar.size(), 2u);
  EXPECT_EQ(similar[0].size(), 3u);
  EXPECT_EQ(std::count(similar[0].begin(), similar[0].end(), 2u), 0);
  EXPECT_TRUE(similar[1].empty());
}

TEST(SimilarImageCalculatorWithVladTest, ReturnsNothingWithoutEnoughDescriptors) {
  const std::vector<domain::sfm::ImageFeatures> features = {SceneFeatures(1, 2, 10),
                                                            SceneFeatures(1, 3, 10)};
  EXPECT_TRUE(SimilarImageCalculatorWithVlad::Run(features, {0}, 5)[0].empty());
  EXPECT_TRUE(SimilarImageCalculatorWithVlad::Run({}, {}, 5).empty());
  std::vector<domain::sfm::ImageFeatures> enough = {SceneFeatures(1, 2, 80),
                                                    SceneFeatures(1, 3, 80)};
  EXPECT_TRUE(SimilarImageCalculatorWithVlad::Run(enough, {0}, 0)[0].empty());
}

}  // namespace phase::core::geometry
