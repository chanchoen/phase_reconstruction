#include "infrastructure/depth/depth_estimator_factory_with_depth_anything.h"

#include <stdexcept>
#include <utility>

#include "infrastructure/depth/depth_anything_model_locator.h"

namespace phase::infrastructure::depth {

DepthEstimatorFactoryWithDepthAnything::DepthEstimatorFactoryWithDepthAnything(
    std::filesystem::path model_directory, std::shared_ptr<onnx::InferenceRuntime> runtime,
    std::filesystem::path compiled_model_cache_directory)
    : model_directory_(std::move(model_directory)),
      compiled_model_cache_directory_(std::move(compiled_model_cache_directory)),
      runtime_(std::move(runtime)) {
  if (runtime_ == nullptr) {
    throw std::invalid_argument("The depth estimator factory needs an inference runtime.");
  }
}

core::ports::DepthModel DepthEstimatorFactoryWithDepthAnything::Create() {
  core::ports::DepthModel model;
  const DepthAnythingModelLocation location = DepthAnythingModelLocator::Run(model_directory_);
  if (location.model_file().empty()) {
    model.set_reason(location.reason());
    return model;
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  if (estimator_ == nullptr || identity_ != location.identity()) {
    estimator_ = std::make_shared<DepthEstimatorWithDepthAnything>(runtime_, location.model_file(),
                                                                   compiled_model_cache_directory_);
    identity_ = location.identity();
  }
  model.set_estimator(estimator_);
  model.set_identity(identity_);
  return model;
}

std::string DepthEstimatorFactoryWithDepthAnything::ModelIdentity() {
  return DepthAnythingModelLocator::Run(model_directory_).identity();
}

void DepthEstimatorFactoryWithDepthAnything::ReleaseModel() {
  const std::lock_guard<std::mutex> lock(mutex_);
  estimator_.reset();
  identity_.clear();
}

}  // namespace phase::infrastructure::depth
