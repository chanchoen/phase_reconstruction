#include "infrastructure/onnx/inference_runtime.h"

namespace phase::infrastructure::onnx {

const std::vector<std::string>& InferenceSessionOptions::execution_providers() const {
  return execution_providers_;
}

std::vector<std::string>& InferenceSessionOptions::execution_providers() {
  return execution_providers_;
}

void InferenceSessionOptions::set_execution_providers(
    const std::vector<std::string>& execution_providers) {
  execution_providers_ = execution_providers;
}

int InferenceSessionOptions::intra_op_threads() const {
  return intra_op_threads_;
}

void InferenceSessionOptions::set_intra_op_threads(int intra_op_threads) {
  intra_op_threads_ = intra_op_threads;
}

bool InferenceSessionOptions::is_graph_fusion() const {
  return is_graph_fusion_;
}

void InferenceSessionOptions::set_is_graph_fusion(bool is_graph_fusion) {
  is_graph_fusion_ = is_graph_fusion;
}

bool InferenceSessionOptions::is_quantized_weight_folding() const {
  return is_quantized_weight_folding_;
}

void InferenceSessionOptions::set_is_quantized_weight_folding(bool is_quantized_weight_folding) {
  is_quantized_weight_folding_ = is_quantized_weight_folding;
}

bool InferenceSessionOptions::is_coreml_matmul_add_fusion() const {
  return is_coreml_matmul_add_fusion_;
}

void InferenceSessionOptions::set_is_coreml_matmul_add_fusion(bool is_coreml_matmul_add_fusion) {
  is_coreml_matmul_add_fusion_ = is_coreml_matmul_add_fusion;
}

const std::filesystem::path& InferenceSessionOptions::compiled_model_cache_directory() const {
  return compiled_model_cache_directory_;
}

void InferenceSessionOptions::set_compiled_model_cache_directory(
    const std::filesystem::path& compiled_model_cache_directory) {
  compiled_model_cache_directory_ = compiled_model_cache_directory;
}

const std::map<std::string, std::int64_t>& InferenceSessionOptions::fixed_dimensions() const {
  return fixed_dimensions_;
}

std::map<std::string, std::int64_t>& InferenceSessionOptions::fixed_dimensions() {
  return fixed_dimensions_;
}

void InferenceSessionOptions::set_fixed_dimensions(
    const std::map<std::string, std::int64_t>& fixed_dimensions) {
  fixed_dimensions_ = fixed_dimensions;
}

}  // namespace phase::infrastructure::onnx
