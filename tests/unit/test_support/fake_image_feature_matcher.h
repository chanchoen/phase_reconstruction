#ifndef TEST_UNIT_TEST_SUPPORT_FAKE_IMAGE_FEATURE_MATCHER_H_
#define TEST_UNIT_TEST_SUPPORT_FAKE_IMAGE_FEATURE_MATCHER_H_

#include <cstddef>
#include <memory>
#include <stop_token>
#include <vector>

#include "core/ports/reconstruction/image_feature_matcher.h"

namespace phase::test_support {

class FakeImageFeatureMatcher final : public core::ports::ImageFeatureMatcher {
 public:
  std::vector<domain::sfm::ViewGraphPair> Run(
      const std::vector<domain::sfm::ImageFeatures>& features,
      const std::vector<domain::sfm::ViewGraphPair>& pairs,
      std::shared_ptr<core::ports::ProgressReporter> progress_reporter, std::stop_token) override {
    ++run_count;
    image_count = features.size();
    pair_count = pairs.size();
    progress_reporter->Report(1.0f);
    return pairs;
  }

  std::size_t run_count = 0;
  std::size_t image_count = 0;
  std::size_t pair_count = 0;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_FAKE_IMAGE_FEATURE_MATCHER_H_
