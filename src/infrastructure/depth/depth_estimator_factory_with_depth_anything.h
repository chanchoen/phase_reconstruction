#ifndef INFRASTRUCTURE_DEPTH_DEPTH_ESTIMATOR_FACTORY_WITH_DEPTH_ANYTHING_H_
#define INFRASTRUCTURE_DEPTH_DEPTH_ESTIMATOR_FACTORY_WITH_DEPTH_ANYTHING_H_

#include <filesystem>
#include <memory>
#include <mutex>
#include <string>

#include "core/ports/reconstruction/depth_estimator_factory.h"
#include "infrastructure/depth/depth_estimator_with_depth_anything.h"
#include "infrastructure/onnx/inference_runtime.h"

namespace phase::infrastructure::depth {

class DepthEstimatorFactoryWithDepthAnything final : public core::ports::DepthEstimatorFactory {
 public:
  DepthEstimatorFactoryWithDepthAnything(std::filesystem::path model_directory,
                                         std::shared_ptr<onnx::InferenceRuntime> runtime,
                                         std::filesystem::path compiled_model_cache_directory = {});

  core::ports::DepthModel Create() override;
  std::string ModelIdentity() override;
  void ReleaseModel() override;

 private:
  std::filesystem::path model_directory_;
  std::filesystem::path compiled_model_cache_directory_;
  std::mutex mutex_;
  std::shared_ptr<onnx::InferenceRuntime> runtime_;
  std::string identity_;
  std::shared_ptr<DepthEstimatorWithDepthAnything> estimator_;
};

}  // namespace phase::infrastructure::depth

#endif  // INFRASTRUCTURE_DEPTH_DEPTH_ESTIMATOR_FACTORY_WITH_DEPTH_ANYTHING_H_
