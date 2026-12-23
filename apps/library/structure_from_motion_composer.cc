#include "apps/library/structure_from_motion_composer.h"

#include <utility>

#include "infrastructure/sfm/sparse_mapper_with_global_positioning.h"
#include "infrastructure/sfm/vulkan/bundle_adjustment_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/global_positioning_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/image_feature_extractor_with_vulkan.h"
#include "infrastructure/sfm/vulkan/image_feature_matcher_with_vulkan.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"

namespace phase::apps::library {

const std::shared_ptr<core::ports::ImageFeatureExtractor>&
StructureFromMotionPorts::feature_extractor() const {
  return feature_extractor_;
}

void StructureFromMotionPorts::set_feature_extractor(
    std::shared_ptr<core::ports::ImageFeatureExtractor> feature_extractor) {
  feature_extractor_ = std::move(feature_extractor);
}

const std::shared_ptr<core::ports::ImageFeatureMatcher>& StructureFromMotionPorts::feature_matcher()
    const {
  return feature_matcher_;
}

void StructureFromMotionPorts::set_feature_matcher(
    std::shared_ptr<core::ports::ImageFeatureMatcher> feature_matcher) {
  feature_matcher_ = std::move(feature_matcher);
}

const std::shared_ptr<core::ports::SparseMapper>& StructureFromMotionPorts::sparse_mapper() const {
  return sparse_mapper_;
}

void StructureFromMotionPorts::set_sparse_mapper(
    std::shared_ptr<core::ports::SparseMapper> sparse_mapper) {
  sparse_mapper_ = std::move(sparse_mapper);
}

StructureFromMotionPorts StructureFromMotionComposer::Run() {
  const std::shared_ptr<infrastructure::sfm::StructureFromMotionDevice> device =
      std::make_shared<infrastructure::sfm::StructureFromMotionDevice>();
  StructureFromMotionPorts ports;
  ports.set_feature_extractor(
      std::make_shared<infrastructure::sfm::ImageFeatureExtractorWithVulkan>(device));
  ports.set_feature_matcher(
      std::make_shared<infrastructure::sfm::ImageFeatureMatcherWithVulkan>(device));
  ports.set_sparse_mapper(std::make_shared<infrastructure::sfm::SparseMapperWithGlobalPositioning>(
      std::make_shared<infrastructure::sfm::GlobalPositioningSolverWithVulkan>(device),
      std::make_shared<infrastructure::sfm::BundleAdjustmentSolverWithVulkan>(device)));
  return ports;
}

}  // namespace phase::apps::library
