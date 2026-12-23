#include "infrastructure/sfm/vulkan/image_feature_extractor_with_vulkan.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <random>
#include <vector>

#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"

namespace phase::infrastructure::sfm {

static domain::frame::RgbImage GrayImage(int width, int height, const std::vector<float>& values) {
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  image.pixels().resize(values.size() * domain::frame::RgbImage::kChannelCount_);
  for (std::size_t pixel = 0; pixel < values.size(); ++pixel) {
    const std::uint8_t code =
        static_cast<std::uint8_t>(std::lround(std::clamp(values[pixel], 0.0f, 1.0f) * 255.0f));
    for (std::size_t channel = 0; channel < domain::frame::RgbImage::kChannelCount_; ++channel) {
      image.pixels()[pixel * domain::frame::RgbImage::kChannelCount_ + channel] = code;
    }
  }
  return image;
}

static void AddBlob(int width, int height, float center_x, float center_y, float sigma,
                    float amplitude, std::vector<float>* values) {
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const float dx = static_cast<float>(x) + 0.5f - center_x;
      const float dy = static_cast<float>(y) + 0.5f - center_y;
      (*values)[static_cast<std::size_t>(y) * width + x] +=
          amplitude * std::exp(-(dx * dx + dy * dy) / (2.0f * sigma * sigma));
    }
  }
}

static domain::frame::RgbImage TexturedImage(int width, int height) {
  std::vector<float> values(static_cast<std::size_t>(width) * height, 0.5f);
  std::mt19937 generator(7);
  std::uniform_real_distribution<float> unit(0.0f, 1.0f);
  for (int blob = 0; blob < 160; ++blob) {
    const float sigma_x = 1.5f + 5.0f * unit(generator);
    AddBlob(width, height, unit(generator) * static_cast<float>(width),
            unit(generator) * static_cast<float>(height), sigma_x, 0.5f * (unit(generator) - 0.5f),
            &values);
  }
  for (int stripe = 0; stripe < 40; ++stripe) {
    const int x = static_cast<int>(unit(generator) * static_cast<float>(width - 12));
    const int y = static_cast<int>(unit(generator) * static_cast<float>(height - 12));
    const int stripe_width = 2 + static_cast<int>(unit(generator) * 9.0f);
    const int stripe_height = 2 + static_cast<int>(unit(generator) * 9.0f);
    const float shade = 0.4f * (unit(generator) - 0.5f);
    for (int row = y; row < y + stripe_height; ++row) {
      for (int column = x; column < x + stripe_width; ++column) {
        values[static_cast<std::size_t>(row) * width + column] += shade;
      }
    }
  }
  return GrayImage(width, height, values);
}

static domain::frame::RgbImage QuarterTurned(const domain::frame::RgbImage& image) {
  domain::frame::RgbImage turned;
  turned.set_width(image.height());
  turned.set_height(image.width());
  turned.pixels().resize(image.pixels().size());
  const std::size_t channel_count = domain::frame::RgbImage::kChannelCount_;
  for (int y = 0; y < image.height(); ++y) {
    for (int x = 0; x < image.width(); ++x) {
      const std::size_t source = (static_cast<std::size_t>(y) * image.width() + x) * channel_count;
      const std::size_t target =
          (static_cast<std::size_t>(x) * turned.width() + (image.height() - 1 - y)) * channel_count;
      for (std::size_t channel = 0; channel < channel_count; ++channel) {
        turned.pixels()[target + channel] = image.pixels()[source + channel];
      }
    }
  }
  return turned;
}

static Eigen::Index NearestDescriptor(const domain::sfm::ImageFeatures& features,
                                      const Eigen::Matrix<int, 1, Eigen::Dynamic>& query) {
  Eigen::Index best = -1;
  int best_distance = 0;
  for (Eigen::Index row = 0; row < features.descriptors().rows(); ++row) {
    const int distance = (features.descriptors().row(row).cast<int>() - query).squaredNorm();
    if (best < 0 || distance < best_distance) {
      best = row;
      best_distance = distance;
    }
  }
  return best;
}

static std::shared_ptr<StructureFromMotionDevice> TestDevice() {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  return device == nullptr ? nullptr : std::make_shared<StructureFromMotionDevice>(device);
}

TEST(ImageFeatureExtractorWithVulkanTest, RejectsAMissingDevice) {
  EXPECT_THROW(ImageFeatureExtractorWithVulkan(nullptr), std::invalid_argument);
}

TEST(ImageFeatureExtractorWithVulkanTest, FindsBlobsAtTheirCentersAndScales) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const int width = 256;
  const int height = 192;
  const float centers[3][3] = {{60.3f, 50.6f, 3.0f}, {150.2f, 90.4f, 5.0f}, {200.7f, 140.3f, 8.0f}};
  std::vector<float> values(static_cast<std::size_t>(width) * height, 0.2f);
  for (const auto& center : centers) {
    AddBlob(width, height, center[0], center[1], center[2], 0.6f, &values);
  }
  ImageFeatureExtractorWithVulkan extractor(device);
  const std::vector<domain::sfm::ImageFeatures> features =
      extractor.Run({GrayImage(width, height, values)}, 1000, {});

  ASSERT_EQ(features.size(), 1u);
  ASSERT_TRUE(features[0].IsValid());
  for (const auto& center : centers) {
    bool is_found = false;
    for (Eigen::Index row = 0; row < features[0].keypoints().rows(); ++row) {
      const Eigen::RowVector4f keypoint = features[0].keypoints().row(row);
      if (std::hypot(keypoint(0) - center[0], keypoint(1) - center[1]) < 1.0f &&
          keypoint(2) > 0.6f * center[2] && keypoint(2) < 1.6f * center[2]) {
        is_found = true;
      }
    }
    EXPECT_TRUE(is_found) << "no keypoint at the blob of sigma " << center[2];
  }
}

TEST(ImageFeatureExtractorWithVulkanTest, FindsNothingInAFlatImage) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  ImageFeatureExtractorWithVulkan extractor(device);
  const std::vector<domain::sfm::ImageFeatures> features = extractor.Run(
      {GrayImage(64, 64, std::vector<float>(64 * 64, 0.5f)), domain::frame::RgbImage()}, 1000, {});
  ASSERT_EQ(features.size(), 2u);
  EXPECT_EQ(features[0].FeatureCount(), 0u);
  EXPECT_EQ(features[1].FeatureCount(), 0u);
  EXPECT_TRUE(features[0].IsValid());
}

TEST(ImageFeatureExtractorWithVulkanTest, RepeatsTheSameFeaturesForTheSameImage) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::RgbImage image = TexturedImage(320, 240);
  ImageFeatureExtractorWithVulkan extractor(device);
  const std::vector<domain::sfm::ImageFeatures> features = extractor.Run({image, image}, 4000, {});
  ASSERT_EQ(features.size(), 2u);
  ASSERT_GT(features[0].FeatureCount(), 50u);
  ASSERT_EQ(features[0].FeatureCount(), features[1].FeatureCount());
  EXPECT_TRUE(features[0].keypoints() == features[1].keypoints());
  EXPECT_TRUE(features[0].descriptors() == features[1].descriptors());
}

TEST(ImageFeatureExtractorWithVulkanTest, KeepsTheCoarsestKeypointsWithinTheLimit) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::RgbImage image = TexturedImage(320, 240);
  ImageFeatureExtractorWithVulkan extractor(device);
  const domain::sfm::ImageFeatures all = extractor.Run({image}, 4000, {})[0];
  const domain::sfm::ImageFeatures few = extractor.Run({image}, 40, {})[0];
  ASSERT_GT(all.FeatureCount(), 80u);
  EXPECT_LE(few.FeatureCount(), 80u);
  EXPECT_GT(few.FeatureCount(), 0u);
  EXPECT_GT(few.keypoints().col(2).minCoeff(), all.keypoints().col(2).minCoeff());
}

TEST(ImageFeatureExtractorWithVulkanTest, DescribesAQuarterTurnedImageTheSameWay) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::RgbImage image = TexturedImage(320, 240);
  ImageFeatureExtractorWithVulkan extractor(device);
  const std::vector<domain::sfm::ImageFeatures> features =
      extractor.Run({image, QuarterTurned(image)}, 4000, {});
  ASSERT_EQ(features.size(), 2u);
  ASSERT_GT(features[0].FeatureCount(), 50u);
  ASSERT_GT(features[1].FeatureCount(), 50u);

  const float quarter_turn = 1.5707963f;
  const float full_turn = 4.0f * quarter_turn;
  std::size_t matched_count = 0;
  for (Eigen::Index row = 0; row < features[0].keypoints().rows(); ++row) {
    const Eigen::Index nearest =
        NearestDescriptor(features[1], features[0].descriptors().row(row).cast<int>());
    const Eigen::RowVector4f keypoint = features[0].keypoints().row(row);
    const Eigen::RowVector4f turned = features[1].keypoints().row(nearest);
    const float expected_x = static_cast<float>(image.height()) - keypoint(1);
    const float expected_y = keypoint(0);
    float turn = turned(3) - keypoint(3) - quarter_turn;
    turn -= full_turn * std::round(turn / full_turn);
    if (std::hypot(turned(0) - expected_x, turned(1) - expected_y) < 1.5f &&
        std::abs(turn) < 0.2f) {
      ++matched_count;
    }
  }
  EXPECT_GT(static_cast<double>(matched_count),
            0.8 * static_cast<double>(features[0].FeatureCount()));
}

TEST(ImageFeatureExtractorWithVulkanTest, StopsBetweenImages) {
  const std::shared_ptr<StructureFromMotionDevice> device = TestDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  std::stop_source stop;
  stop.request_stop();
  ImageFeatureExtractorWithVulkan extractor(device);
  EXPECT_TRUE(extractor.Run({TexturedImage(64, 64)}, 100, stop.get_token()).empty());
}

}  // namespace phase::infrastructure::sfm
