#ifndef APPS_LIBRARY_STRUCTURE_FROM_MOTION_COMPOSER_H_
#define APPS_LIBRARY_STRUCTURE_FROM_MOTION_COMPOSER_H_

#include <memory>

#include "core/ports/reconstruction/image_feature_extractor.h"
#include "core/ports/reconstruction/image_feature_matcher.h"
#include "core/ports/reconstruction/sparse_mapper.h"

namespace phase::apps::library {

class StructureFromMotionPorts {
 public:
  const std::shared_ptr<core::ports::ImageFeatureExtractor>& feature_extractor() const;
  void set_feature_extractor(std::shared_ptr<core::ports::ImageFeatureExtractor> feature_extractor);
  const std::shared_ptr<core::ports::ImageFeatureMatcher>& feature_matcher() const;
  void set_feature_matcher(std::shared_ptr<core::ports::ImageFeatureMatcher> feature_matcher);
  const std::shared_ptr<core::ports::SparseMapper>& sparse_mapper() const;
  void set_sparse_mapper(std::shared_ptr<core::ports::SparseMapper> sparse_mapper);

 private:
  std::shared_ptr<core::ports::ImageFeatureExtractor> feature_extractor_;
  std::shared_ptr<core::ports::ImageFeatureMatcher> feature_matcher_;
  std::shared_ptr<core::ports::SparseMapper> sparse_mapper_;
};

class StructureFromMotionComposer {
 public:
  static StructureFromMotionPorts Run();
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_STRUCTURE_FROM_MOTION_COMPOSER_H_
