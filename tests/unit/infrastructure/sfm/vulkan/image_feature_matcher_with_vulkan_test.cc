#include "infrastructure/sfm/vulkan/image_feature_matcher_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <random>
#include <vector>

#include "core/ports/common/null_progress_reporter.h"
#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"
#include "test_support/cpu_reference/image_feature_matcher_with_cpu_reference.h"

namespace phase::infrastructure::sfm {

static domain::sfm::ImageFeatures RandomFeatures(std::size_t count, std::uint32_t seed) {
  std::mt19937 generator(seed);
  std::uniform_real_distribution<float> unit(0.0f, 1.0f);
  domain::sfm::ImageFeatures features;
  features.keypoints().setZero(static_cast<Eigen::Index>(count), 4);
  features.descriptors().resize(static_cast<Eigen::Index>(count),
                                domain::sfm::ImageFeatures::kDescriptorSize_);
  for (Eigen::Index row = 0; row < features.descriptors().rows(); ++row) {
    Eigen::VectorXf values(domain::sfm::ImageFeatures::kDescriptorSize_);
    for (Eigen::Index element = 0; element < values.size(); ++element) {
      values(element) = unit(generator) * unit(generator);
    }
    values /= values.sum();
    for (Eigen::Index element = 0; element < values.size(); ++element) {
      features.descriptors()(row, element) = static_cast<std::uint8_t>(std::min(
          255.0f,
          std::round(domain::sfm::ImageFeatures::kDescriptorNorm_ * std::sqrt(values(element)))));
    }
  }
  return features;
}

static domain::sfm::ImageFeatures ShuffledWithNoise(const domain::sfm::ImageFeatures& source,
                                                    std::uint32_t seed,
                                                    std::vector<Eigen::Index>* source_rows) {
  std::mt19937 generator(seed);
  std::uniform_int_distribution<int> noise(-2, 2);
  source_rows->resize(static_cast<std::size_t>(source.descriptors().rows()));
  for (std::size_t row = 0; row < source_rows->size(); ++row) {
    (*source_rows)[row] = static_cast<Eigen::Index>(row);
  }
  std::shuffle(source_rows->begin(), source_rows->end(), generator);
  domain::sfm::ImageFeatures shuffled;
  shuffled.keypoints().setZero(source.keypoints().rows(), 4);
  shuffled.descriptors().resize(source.descriptors().rows(), source.descriptors().cols());
  for (Eigen::Index row = 0; row < shuffled.descriptors().rows(); ++row) {
    for (Eigen::Index element = 0; element < shuffled.descriptors().cols(); ++element) {
      const int value =
          source.descriptors()((*source_rows)[static_cast<std::size_t>(row)], element) +
          noise(generator);
      shuffled.descriptors()(row, element) = static_cast<std::uint8_t>(std::clamp(value, 0, 255));
    }
  }
  return shuffled;
}

static domain::sfm::ViewGraphPair PairOf(std::size_t first, std::size_t second) {
  domain::sfm::ViewGraphPair pair;
  pair.set_first_image(first);
  pair.set_second_image(second);
  return pair;
}

static std::shared_ptr<StructureFromMotionDevice> TestDevice() {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  return device == nullptr ? nullptr : std::make_shared<StructureFromMotionDevice>(device);
}

TEST(ImageFeatureMatcherWithVulkanTest, RejectsAMissingDevice) {
  EXPECT_THROW(ImageFeatureMatcherWithVulkan(nullptr), std::invalid_argument);
}

TEST(ImageFeatureMatcherWithVulkanTest, MatchesEveryFeatureOfAShuffledNoisyCopy) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::sfm::ImageFeatures first = RandomFeatures(300, 3);
  std::vector<Eigen::Index> source_rows;
  const domain::sfm::ImageFeatures second = ShuffledWithNoise(first, 4, &source_rows);
  ImageFeatureMatcherWithVulkan matcher(device);
  const std::vector<domain::sfm::ViewGraphPair> matched = matcher.Run(
      {first, second}, {PairOf(0, 1)}, std::make_shared<core::ports::NullProgressReporter>(), {});

  ASSERT_EQ(matched.size(), 1u);
  ASSERT_EQ(matched[0].matches().rows(), 300);
  for (Eigen::Index match = 0; match < matched[0].matches().rows(); ++match) {
    EXPECT_EQ(source_rows[matched[0].matches()(match, 1)],
              static_cast<Eigen::Index>(matched[0].matches()(match, 0)));
  }
}

TEST(ImageFeatureMatcherWithVulkanTest, AgreesWithTheCpuReference) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  std::vector<domain::sfm::ImageFeatures> features;
  std::vector<Eigen::Index> source_rows;
  features.push_back(RandomFeatures(257, 11));
  features.push_back(ShuffledWithNoise(features[0], 12, &source_rows));
  features.push_back(RandomFeatures(190, 13));
  features.push_back(domain::sfm::ImageFeatures());
  features.push_back(ShuffledWithNoise(features[2], 14, &source_rows));
  const std::vector<domain::sfm::ViewGraphPair> pairs = {PairOf(0, 1), PairOf(1, 2), PairOf(2, 4),
                                                         PairOf(0, 3), PairOf(4, 0)};
  ImageFeatureMatcherWithVulkan matcher(device);
  ImageFeatureMatcherWithCpuReference reference;
  const std::vector<domain::sfm::ViewGraphPair> matched =
      matcher.Run(features, pairs, std::make_shared<core::ports::NullProgressReporter>(), {});
  const std::vector<domain::sfm::ViewGraphPair> expected =
      reference.Run(features, pairs, std::make_shared<core::ports::NullProgressReporter>(), {});

  ASSERT_EQ(matched.size(), expected.size());
  for (std::size_t pair = 0; pair < matched.size(); ++pair) {
    EXPECT_EQ(matched[pair].first_image(), pairs[pair].first_image());
    EXPECT_EQ(matched[pair].second_image(), pairs[pair].second_image());
    ASSERT_EQ(matched[pair].matches().rows(), expected[pair].matches().rows()) << "pair " << pair;
    EXPECT_TRUE(matched[pair].matches() == expected[pair].matches()) << "pair " << pair;
  }
  EXPECT_EQ(matched[0].matches().rows(), 257);
  EXPECT_EQ(matched[3].matches().rows(), 0);
}

static domain::sfm::ImageFeatures FirstRows(const domain::sfm::ImageFeatures& source,
                                            Eigen::Index count) {
  domain::sfm::ImageFeatures features;
  features.keypoints().setZero(count, 4);
  features.descriptors() = source.descriptors().topRows(count);
  return features;
}

static domain::sfm::ImageFeatures EachRowTwice(const domain::sfm::ImageFeatures& source) {
  domain::sfm::ImageFeatures features;
  const Eigen::Index count = source.descriptors().rows();
  features.keypoints().setZero(2 * count, 4);
  features.descriptors().resize(2 * count, source.descriptors().cols());
  for (Eigen::Index row = 0; row < count; ++row) {
    features.descriptors().row(2 * row) = source.descriptors().row(row);
    features.descriptors().row(2 * row + 1) = source.descriptors().row(row);
  }
  return features;
}

TEST(ImageFeatureMatcherWithVulkanTest,
     AgreesWithTheCpuReferenceAcrossTileEdgesTiesAndEmptyImages) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::sfm::ImageFeatures base = RandomFeatures(200, 21);
  std::vector<domain::sfm::ImageFeatures> features = {domain::sfm::ImageFeatures()};
  std::vector<Eigen::Index> source_rows;
  for (const Eigen::Index count : {1, 31, 33, 63, 64, 65, 131, 200}) {
    features.push_back(
        ShuffledWithNoise(FirstRows(base, count), static_cast<std::uint32_t>(count), &source_rows));
  }
  features.push_back(EachRowTwice(FirstRows(base, 70)));
  std::vector<domain::sfm::ViewGraphPair> pairs;
  for (std::size_t first = 0; first < features.size(); ++first) {
    for (std::size_t second = first + 1; second < features.size(); ++second) {
      pairs.push_back(PairOf(first, second));
      pairs.push_back(PairOf(second, first));
    }
  }
  ImageFeatureMatcherWithVulkan matcher(device);
  ImageFeatureMatcherWithCpuReference reference;
  const std::vector<domain::sfm::ViewGraphPair> matched =
      matcher.Run(features, pairs, std::make_shared<core::ports::NullProgressReporter>(), {});
  const std::vector<domain::sfm::ViewGraphPair> expected =
      reference.Run(features, pairs, std::make_shared<core::ports::NullProgressReporter>(), {});

  ASSERT_EQ(matched.size(), expected.size());
  std::size_t match_count = 0;
  for (std::size_t pair = 0; pair < matched.size(); ++pair) {
    ASSERT_EQ(matched[pair].matches().rows(), expected[pair].matches().rows()) << "pair " << pair;
    EXPECT_TRUE(matched[pair].matches() == expected[pair].matches()) << "pair " << pair;
    match_count += static_cast<std::size_t>(matched[pair].matches().rows());
  }
  EXPECT_GT(match_count, 0u);
}

TEST(ImageFeatureMatcherWithVulkanTest, ReturnsThePairsUnmatchedWithoutFeatures) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  ImageFeatureMatcherWithVulkan matcher(device);
  const std::vector<domain::sfm::ViewGraphPair> matched =
      matcher.Run({domain::sfm::ImageFeatures(), domain::sfm::ImageFeatures()}, {PairOf(0, 1)},
                  std::make_shared<core::ports::NullProgressReporter>(), {});
  ASSERT_EQ(matched.size(), 1u);
  EXPECT_EQ(matched[0].matches().rows(), 0);
}

TEST(ImageFeatureMatcherWithVulkanTest, RejectsAPairOutsideTheFeatureList) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  ImageFeatureMatcherWithVulkan matcher(device);
  EXPECT_THROW(matcher.Run({RandomFeatures(4, 1)}, {PairOf(0, 1)},
                           std::make_shared<core::ports::NullProgressReporter>(), {}),
               std::invalid_argument);
  EXPECT_THROW(matcher.Run({RandomFeatures(4, 1)}, {PairOf(0, 0)},
                           std::make_shared<core::ports::NullProgressReporter>(), {}),
               std::invalid_argument);
}

TEST(ImageFeatureMatcherWithVulkanTest, StopsBeforeMatching) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  std::stop_source stop;
  stop.request_stop();
  const domain::sfm::ImageFeatures features = RandomFeatures(50, 2);
  ImageFeatureMatcherWithVulkan matcher(device);
  const std::vector<domain::sfm::ViewGraphPair> matched =
      matcher.Run({features, features}, {PairOf(0, 1)},
                  std::make_shared<core::ports::NullProgressReporter>(), stop.get_token());
  ASSERT_EQ(matched.size(), 1u);
  EXPECT_EQ(matched[0].matches().rows(), 0);
}

}  // namespace phase::infrastructure::sfm
