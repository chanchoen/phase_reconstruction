#include "test_support/cpu_reference/image_feature_matcher_with_cpu_reference.h"

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "core/ports/common/null_progress_reporter.h"

namespace phase::infrastructure::sfm {

static domain::sfm::ImageFeatures FeaturesOf(const std::vector<std::vector<int>>& hot_elements) {
  domain::sfm::ImageFeatures features;
  features.keypoints().setZero(static_cast<Eigen::Index>(hot_elements.size()), 4);
  features.descriptors().setZero(static_cast<Eigen::Index>(hot_elements.size()),
                                 domain::sfm::ImageFeatures::kDescriptorSize_);
  for (std::size_t row = 0; row < hot_elements.size(); ++row) {
    for (const int element : hot_elements[row]) {
      features.descriptors()(static_cast<Eigen::Index>(row), element) = 255;
    }
  }
  return features;
}

static domain::sfm::ViewGraphPair PairOf(std::size_t first, std::size_t second) {
  domain::sfm::ViewGraphPair pair;
  pair.set_first_image(first);
  pair.set_second_image(second);
  return pair;
}

TEST(ImageFeatureMatcherWithCpuReferenceTest, KeepsOnlyMutualBestMatches) {
  const domain::sfm::ImageFeatures first = FeaturesOf({{0, 1, 2, 3}, {10, 11, 12, 13}});
  const domain::sfm::ImageFeatures second =
      FeaturesOf({{10, 11, 12, 13}, {40, 41, 42, 43}, {0, 1, 2, 3}});
  ImageFeatureMatcherWithCpuReference matcher;
  const std::vector<domain::sfm::ViewGraphPair> matched = matcher.Run(
      {first, second}, {PairOf(0, 1)}, std::make_shared<core::ports::NullProgressReporter>(), {});
  ASSERT_EQ(matched.size(), 1u);
  ASSERT_EQ(matched[0].matches().rows(), 2);
  EXPECT_EQ(matched[0].matches()(0, 0), 0u);
  EXPECT_EQ(matched[0].matches()(0, 1), 2u);
  EXPECT_EQ(matched[0].matches()(1, 0), 1u);
  EXPECT_EQ(matched[0].matches()(1, 1), 0u);
}

TEST(ImageFeatureMatcherWithCpuReferenceTest, DropsAMatchWhoseSecondBestIsAsClose) {
  const domain::sfm::ImageFeatures first = FeaturesOf({{0, 1, 2, 3}});
  const domain::sfm::ImageFeatures second = FeaturesOf({{0, 1, 2, 3}, {0, 1, 2, 3}});
  ImageFeatureMatcherWithCpuReference matcher;
  const std::vector<domain::sfm::ViewGraphPair> matched = matcher.Run(
      {first, second}, {PairOf(0, 1)}, std::make_shared<core::ports::NullProgressReporter>(), {});
  ASSERT_EQ(matched.size(), 1u);
  EXPECT_EQ(matched[0].matches().rows(), 0);
}

TEST(ImageFeatureMatcherWithCpuReferenceTest, RejectsAPairOutsideTheFeatureList) {
  ImageFeatureMatcherWithCpuReference matcher;
  EXPECT_THROW(matcher.Run({FeaturesOf({{0}})}, {PairOf(0, 1)},
                           std::make_shared<core::ports::NullProgressReporter>(), {}),
               std::invalid_argument);
}

}  // namespace phase::infrastructure::sfm
