#ifndef INFRASTRUCTURE_ONNX_INFERENCE_SESSION_WITH_ONNX_RUNTIME_H_
#define INFRASTRUCTURE_ONNX_INFERENCE_SESSION_WITH_ONNX_RUNTIME_H_

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "wrapped_external/onnxruntime_include.h"

#include "infrastructure/onnx/inference_runtime.h"
#include "infrastructure/onnx/model_file_hash_reader.h"
#include "infrastructure/onnx/onnx_environment.h"

namespace phase::infrastructure::onnx {

class InferenceSessionWithOnnxRuntime : public InferenceSession {
 public:
  InferenceSessionWithOnnxRuntime(std::shared_ptr<OnnxEnvironment> environment,
                                  ModelFileHashReader& hash_reader,
                                  const std::filesystem::path& model_path,
                                  const InferenceSessionOptions& options);

  const std::vector<InferenceTensorInfo>& inputs() const override;
  const std::vector<InferenceTensorInfo>& outputs() const override;
  const std::map<std::string, std::string>& metadata() const override;
  const std::vector<std::string>& execution_providers() const override;
  std::string execution_device() const override;
  std::vector<std::string> skipped_execution_providers() const override;
  std::string model_fingerprint() const override;
  const Ort::MemoryInfo& memory_info() const;

  std::vector<InferenceTensor> Run(const std::vector<NamedInferenceTensor>& inputs,
                                   const std::vector<std::string>& output_names) override;
  std::vector<Ort::Value> Run(const std::vector<std::string>& input_names,
                              const std::vector<Ort::Value>& inputs,
                              const std::vector<std::string>& output_names);

 private:
  void CreateSession(const std::filesystem::path& model_path,
                     const InferenceSessionOptions& options);
  static InferenceSessionOptions CalculateKeyedCacheOptions(const InferenceSessionOptions& options);
  static std::string CalculateCompiledModelKey(const InferenceSessionOptions& options);
  static Ort::SessionOptions CreateSessionOptions(const InferenceSessionOptions& options,
                                                  const std::vector<std::string>& providers);
  std::vector<std::string> AppendExecutionProviders(Ort::SessionOptions* session_options,
                                                    const std::vector<std::string>& providers,
                                                    const InferenceSessionOptions& options);
  void AppendExecutionProvider(Ort::SessionOptions& session_options, const std::string& provider,
                               const InferenceSessionOptions& options);
  static void AppendCoreMlProvider(Ort::SessionOptions& session_options,
                                   const InferenceSessionOptions& options);
  void AppendDirectMlProvider(Ort::SessionOptions& session_options);
  void ReadModelDescription();
  static InferenceTensorInfo ReadTensorInfo(const std::string& name,
                                            const Ort::TypeInfo& type_info);
  static const InferenceTensorInfo* FindTensorInfo(const std::vector<InferenceTensorInfo>& infos,
                                                   const std::string& name);
  static void RequireCompatible(const InferenceTensorInfo& info, const InferenceTensor& tensor);
  void AppendInput(const NamedInferenceTensor& input, std::vector<std::string>* input_names,
                   std::vector<Ort::Value>* input_values) const;
  void RequireEveryInput(const std::vector<std::string>& input_names) const;
  std::vector<std::string> CalculateRequestedOutputs(
      const std::vector<std::string>& output_names) const;
  static std::vector<InferenceTensor> ConvertOutputs(std::vector<Ort::Value> output_values);
  static std::vector<const char*> NamePointers(const std::vector<std::string>& names);

  std::shared_ptr<OnnxEnvironment> environment_;
  Ort::Session session_{nullptr};
  Ort::MemoryInfo memory_info_;
  std::vector<InferenceTensorInfo> inputs_;
  std::vector<InferenceTensorInfo> outputs_;
  std::map<std::string, std::string> metadata_;
  std::vector<std::string> execution_providers_;
  std::vector<std::string> skipped_execution_providers_;
  std::string execution_device_;
  std::string model_fingerprint_;

  static constexpr const char* kDirectMlGraphFusionDisablingKey_ = "ep.dml.disable_graph_fusion";
  static constexpr const char* kQdqDisablingKey_ = "session.disable_quant_qdq";
  static constexpr const char* kDirectMlProvider_ = "dml";
  static constexpr const char* kCoreMlProvider_ = "coreml";
  static constexpr const char* kOptimizerDisablingKey_ =
      "optimization.disable_specified_optimizers";
  static constexpr const char* kMatMulAddFusion_ = "MatMulAddFusion";
  static constexpr const char* kCoreMlModelFormatKey_ = "ModelFormat";
  static constexpr const char* kCoreMlComputeUnitsKey_ = "MLComputeUnits";
  static constexpr const char* kCoreMlModelCacheDirectoryKey_ = "ModelCacheDirectory";
  static constexpr const char* kConfigEnabled_ = "1";
  static constexpr const char* kConfigDisabled_ = "0";
  static constexpr const char* kMatMulAddFusedKey_ = "matmul_add_fused";
  static constexpr const char* kMatMulAddUnfusedKey_ = "matmul_add_unfused";
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_INFERENCE_SESSION_WITH_ONNX_RUNTIME_H_
