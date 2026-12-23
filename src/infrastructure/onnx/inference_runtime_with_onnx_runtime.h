#ifndef INFRASTRUCTURE_ONNX_INFERENCE_RUNTIME_WITH_ONNX_RUNTIME_H_
#define INFRASTRUCTURE_ONNX_INFERENCE_RUNTIME_WITH_ONNX_RUNTIME_H_

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "infrastructure/onnx/inference_runtime.h"
#include "infrastructure/onnx/model_file_hash_reader.h"
#include "infrastructure/onnx/onnx_environment.h"

namespace phase::infrastructure::onnx {

class InferenceRuntimeWithOnnxRuntime : public InferenceRuntime {
 public:
  explicit InferenceRuntimeWithOnnxRuntime(const OnnxEnvironmentSettings& settings = {});

  std::string version() const override;
  std::vector<std::string> available_execution_providers() const override;
  std::vector<std::string> default_execution_providers() const override;
  std::shared_ptr<InferenceSession> Load(const std::filesystem::path& model_path,
                                         const InferenceSessionOptions& options) override;

 private:
  std::shared_ptr<OnnxEnvironment> environment_;
  ModelFileHashReader hash_reader_;
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_INFERENCE_RUNTIME_WITH_ONNX_RUNTIME_H_
