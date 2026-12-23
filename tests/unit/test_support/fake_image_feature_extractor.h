#ifndef TEST_UNIT_TEST_SUPPORT_FAKE_IMAGE_FEATURE_EXTRACTOR_H_
#define TEST_UNIT_TEST_SUPPORT_FAKE_IMAGE_FEATURE_EXTRACTOR_H_

#include <atomic>
#include <chrono>
#include <cstddef>
#include <stop_token>
#include <thread>
#include <vector>

#include "core/ports/reconstruction/image_feature_extractor.h"

namespace phase::test_support {

class FakeImageFeatureExtractor final : public core::ports::ImageFeatureExtractor {
 public:
  std::vector<domain::sfm::ImageFeatures> Run(const std::vector<domain::frame::RgbImage>& images,
                                              std::size_t, std::stop_token stop_token) override {
    ++run_count;
    image_count += images.size();
    if (blocks) {
      is_blocking = true;
      const std::chrono::steady_clock::time_point deadline =
          std::chrono::steady_clock::now() + std::chrono::seconds(20);
      while (!stop_token.stop_requested() && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
      }
      return {};
    }
    if (stop_token.stop_requested()) {
      return {};
    }
    std::vector<domain::sfm::ImageFeatures> features(images.size());
    for (std::size_t image = 0; image < images.size(); ++image) {
      features[image].keypoints().resize(1, 4);
      features[image].keypoints() << 0.5f * static_cast<float>(images[image].width()),
          0.5f * static_cast<float>(images[image].height()), 1.0f, 0.0f;
      features[image].descriptors().setConstant(1, domain::sfm::ImageFeatures::kDescriptorSize_,
                                                45);
    }
    return features;
  }

  std::atomic<int> run_count{0};
  std::atomic<std::size_t> image_count{0};
  std::atomic<bool> blocks{false};
  std::atomic<bool> is_blocking{false};
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_FAKE_IMAGE_FEATURE_EXTRACTOR_H_
