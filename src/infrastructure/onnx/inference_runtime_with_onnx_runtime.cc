#include "infrastructure/onnx/inference_runtime_with_onnx_runtime.h"

#include "infrastructure/onnx/inference_session_with_onnx_runtime.h"
#include "infrastructure/onnx/onnx_execution_provider_list_calculator.h"

namespace phase::infrastructure::onnx {

InferenceRuntimeWithOnnxRuntime::InferenceRuntimeWithOnnxRuntime(
    const OnnxEnvironmentSettings& settings)
    : environment_(std::make_shared<OnnxEnvironment>(settings)) {}

std::string InferenceRuntimeWithOnnxRuntime::version() const {
  return "onnxruntime " + OnnxEnvironment::runtime_version();
}

std::vector<std::string> InferenceRuntimeWithOnnxRuntime::available_execution_providers() const {
  std::vector<std::string> providers;
  for (const auto& runtime_name : Ort::GetAvailableProviders()) {
    const std::string engine_name = OnnxExecutionProviderListCalculator::EngineName(runtime_name);
    if (!engine_name.empty()) {
      providers.push_back(engine_name);
    }
  }
  return providers;
}

std::vector<std::string> InferenceRuntimeWithOnnxRuntime::default_execution_providers() const {
  return OnnxExecutionProviderListCalculator::PlatformDefault();
}

std::shared_ptr<InferenceSession> InferenceRuntimeWithOnnxRuntime::Load(
    const std::filesystem::path& model_path, const InferenceSessionOptions& options) {
  return std::make_shared<InferenceSessionWithOnnxRuntime>(environment_, hash_reader_, model_path,
                                                           options);
}

}  // namespace phase::infrastructure::onnx
