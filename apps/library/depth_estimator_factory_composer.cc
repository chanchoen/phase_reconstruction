#include "apps/library/depth_estimator_factory_composer.h"

#include <stdexcept>

#include "core/io/path/path_text_converter.h"
#include "infrastructure/depth/depth_estimator_factory_with_depth_anything.h"
#include "infrastructure/onnx/inference_runtime_with_onnx_runtime.h"

namespace phase::apps::library {

std::shared_ptr<core::ports::DepthEstimatorFactory> DepthEstimatorFactoryComposer::Run(
    const std::filesystem::path& models_directory) {
  const std::filesystem::path model_directory = models_directory / kDepthModelFolder_;
  const std::shared_ptr<core::ports::DepthEstimatorFactory> factory =
      std::make_shared<infrastructure::depth::DepthEstimatorFactoryWithDepthAnything>(
          model_directory,
          std::make_shared<infrastructure::onnx::InferenceRuntimeWithOnnxRuntime>());
  if (factory->ModelIdentity().empty()) {
    throw std::runtime_error("The depth model in '" +
                             core::io::PathTextConverter::Run(model_directory) +
                             "' is missing or damaged.");
  }
  return factory;
}

}  // namespace phase::apps::library
