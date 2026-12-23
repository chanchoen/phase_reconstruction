#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_IMAGE_FEATURE_MATCHER_WITH_CPU_REFERENCE_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_IMAGE_FEATURE_MATCHER_WITH_CPU_REFERENCE_H_

#include <cstdint>
#include <memory>
#include <stop_token>
#include <vector>

#include "core/ports/reconstruction/image_feature_matcher.h"

namespace phase::infrastructure::sfm {

class ImageFeatureMatcherWithCpuReference final : public core::ports::ImageFeatureMatcher {
 public:
  std::vector<domain::sfm::ViewGraphPair> Run(
      const std::vector<domain::sfm::ImageFeatures>& features,
      const std::vector<domain::sfm::ViewGraphPair>& pairs,
      std::shared_ptr<core::ports::ProgressReporter> progress_reporter,
      std::stop_token stop_token) override;

 private:
  static std::vector<std::uint32_t> BestTargets(const domain::sfm::ImageFeatures& queries,
                                                const domain::sfm::ImageFeatures& targets);

  static constexpr std::uint32_t kNoMatch_ = 0xffffffffu;
};

}  // namespace phase::infrastructure::sfm

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_IMAGE_FEATURE_MATCHER_WITH_CPU_REFERENCE_H_
