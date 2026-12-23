#ifndef INFRASTRUCTURE_ONNX_INFERENCE_RUNTIME_H_
#define INFRASTRUCTURE_ONNX_INFERENCE_RUNTIME_H_

#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "infrastructure/onnx/inference_session.h"

namespace phase::infrastructure::onnx {

class InferenceSessionOptions {
 public:
  const std::vector<std::string>& execution_providers() const;
  std::vector<std::string>& execution_providers();
  void set_execution_providers(const std::vector<std::string>& execution_providers);
  int intra_op_threads() const;
  void set_intra_op_threads(int intra_op_threads);
  bool is_graph_fusion() const;
  void set_is_graph_fusion(bool is_graph_fusion);
  bool is_quantized_weight_folding() const;
  void set_is_quantized_weight_folding(bool is_quantized_weight_folding);
  bool is_coreml_matmul_add_fusion() const;
  void set_is_coreml_matmul_add_fusion(bool is_coreml_matmul_add_fusion);
  const std::filesystem::path& compiled_model_cache_directory() const;
  void set_compiled_model_cache_directory(
      const std::filesystem::path& compiled_model_cache_directory);
  const std::map<std::string, std::int64_t>& fixed_dimensions() const;
  std::map<std::string, std::int64_t>& fixed_dimensions();
  void set_fixed_dimensions(const std::map<std::string, std::int64_t>& fixed_dimensions);

 private:
  std::vector<std::string> execution_providers_;
  int intra_op_threads_ = 0;
  bool is_graph_fusion_ = true;
  bool is_quantized_weight_folding_ = false;
  bool is_coreml_matmul_add_fusion_ = true;
  std::filesystem::path compiled_model_cache_directory_;
  std::map<std::string, std::int64_t> fixed_dimensions_;
};

class InferenceRuntime {
 public:
  virtual ~InferenceRuntime() = default;

  virtual std::string version() const = 0;
  virtual std::vector<std::string> available_execution_providers() const = 0;
  virtual std::vector<std::string> default_execution_providers() const = 0;
  virtual std::shared_ptr<InferenceSession> Load(const std::filesystem::path& model_path,
                                                 const InferenceSessionOptions& options) = 0;

 protected:
  InferenceRuntime() = default;
  InferenceRuntime(const InferenceRuntime&) = default;
  InferenceRuntime& operator=(const InferenceRuntime&) = default;
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_INFERENCE_RUNTIME_H_
