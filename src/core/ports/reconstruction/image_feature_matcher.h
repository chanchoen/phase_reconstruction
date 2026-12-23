#ifndef CORE_PORTS_RECONSTRUCTION_IMAGE_FEATURE_MATCHER_H_
#define CORE_PORTS_RECONSTRUCTION_IMAGE_FEATURE_MATCHER_H_

#include <memory>
#include <stop_token>
#include <vector>

#include "core/ports/common/progress_reporter.h"
#include "domain/sfm/image_features.h"
#include "domain/sfm/view_graph.h"

namespace phase::core::ports {

class ImageFeatureMatcher {
 public:
  virtual ~ImageFeatureMatcher() = default;

  virtual std::vector<domain::sfm::ViewGraphPair> Run(
      const std::vector<domain::sfm::ImageFeatures>& features,
      const std::vector<domain::sfm::ViewGraphPair>& pairs,
      std::shared_ptr<ProgressReporter> progress_reporter, std::stop_token stop_token) = 0;

  static constexpr float kMaxDistance_ = 0.7f;
  static constexpr float kMaxDistanceRatio_ = 0.8f;

 protected:
  ImageFeatureMatcher() = default;
  ImageFeatureMatcher(const ImageFeatureMatcher&) = default;
  ImageFeatureMatcher& operator=(const ImageFeatureMatcher&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_IMAGE_FEATURE_MATCHER_H_
