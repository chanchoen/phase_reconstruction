#include "infrastructure/onnx/inference_session_with_onnx_runtime.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

#include "core/io/path/path_text_converter.h"
#include "infrastructure/onnx/onnx_element_type_converter.h"
#include "infrastructure/onnx/onnx_execution_provider_list_calculator.h"
#include "infrastructure/onnx/onnx_model_fingerprint_calculator.h"
#include "infrastructure/onnx/onnx_tensor_converter.h"
#include "infrastructure/onnx/tensor_view_calculator.h"
#include "infrastructure/platform/current_platform.h"

namespace phase::infrastructure::onnx {

InferenceSessionWithOnnxRuntime::InferenceSessionWithOnnxRuntime(
    std::shared_ptr<OnnxEnvironment> environment, ModelFileHashReader& hash_reader,
    const std::filesystem::path& model_path, const InferenceSessionOptions& options)
    : environment_(std::move(environment)),
      memory_info_(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault)) {
  if (environment_ == nullptr) {
    throw std::invalid_argument("An ONNX session needs the ONNX Runtime environment.");
  }
  std::error_code error;
  if (!std::filesystem::is_regular_file(model_path, error)) {
    throw std::invalid_argument("The model file " + core::io::PathTextConverter::Run(model_path) +
                                " does not exist.");
  }
  CreateSession(model_path, CalculateKeyedCacheOptions(options));
  ReadModelDescription();
  model_fingerprint_ = OnnxModelFingerprintCalculator::Run(hash_reader.Read(model_path), metadata_,
                                                           OnnxEnvironment::runtime_version());
}

InferenceSessionOptions InferenceSessionWithOnnxRuntime::CalculateKeyedCacheOptions(
    const InferenceSessionOptions& options) {
  InferenceSessionOptions keyed = options;
  if (!options.compiled_model_cache_directory().empty()) {
    keyed.set_compiled_model_cache_directory(options.compiled_model_cache_directory() /
                                             OnnxEnvironment::runtime_version() /
                                             CalculateCompiledModelKey(options));
  }
  return keyed;
}

std::string InferenceSessionWithOnnxRuntime::CalculateCompiledModelKey(
    const InferenceSessionOptions& options) {
  std::string key;
  for (const auto& dimension : options.fixed_dimensions()) {
    key += dimension.first + std::to_string(dimension.second) + "_";
  }
  return key +
         (options.is_coreml_matmul_add_fusion() ? kMatMulAddFusedKey_ : kMatMulAddUnfusedKey_);
}

void InferenceSessionWithOnnxRuntime::CreateSession(const std::filesystem::path& model_path,
                                                    const InferenceSessionOptions& options) {
  const OnnxExecutionProviderList list = OnnxExecutionProviderListCalculator::Run(
      options.execution_providers(), Ort::GetAvailableProviders());
  skipped_execution_providers_ = list.skipped();
  std::vector<std::string> providers = list.resolved();
  while (true) {
    Ort::SessionOptions session_options = CreateSessionOptions(options, providers);
    providers = AppendExecutionProviders(&session_options, providers, options);
    try {
      session_ = Ort::Session(environment_->env(), model_path.c_str(), session_options);
      execution_providers_ = providers;
      if (execution_providers_.empty() || execution_providers_.front() != kDirectMlProvider_) {
        execution_device_.clear();
      }
      return;
    } catch (const Ort::Exception& exception) {
      if (providers.size() <= 1) {
        throw std::runtime_error("ONNX Runtime cannot load the model " +
                                 core::io::PathTextConverter::Run(model_path) + ": " +
                                 exception.what());
      }
      skipped_execution_providers_.push_back(providers.front() +
                                             ": the model failed to load: " + exception.what());
      providers.erase(providers.begin());
    }
  }
}

Ort::SessionOptions InferenceSessionWithOnnxRuntime::CreateSessionOptions(
    const InferenceSessionOptions& options, const std::vector<std::string>& providers) {
  Ort::SessionOptions session_options;
  session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
  if (options.intra_op_threads() > 0) {
    session_options.SetIntraOpNumThreads(options.intra_op_threads());
  }
  if (options.is_quantized_weight_folding()) {
    session_options.AddConfigEntry(kQdqDisablingKey_, kConfigEnabled_);
  }
  for (const auto& dimension : options.fixed_dimensions()) {
    Ort::ThrowOnError(Ort::GetApi().AddFreeDimensionOverrideByName(
        session_options, dimension.first.c_str(), dimension.second));
  }
  if (!options.is_coreml_matmul_add_fusion() &&
      std::find(providers.begin(), providers.end(), kCoreMlProvider_) != providers.end()) {
    session_options.AddConfigEntry(kOptimizerDisablingKey_, kMatMulAddFusion_);
  }
  if (std::find(providers.begin(), providers.end(), kDirectMlProvider_) != providers.end()) {
    session_options.DisableMemPattern();
    session_options.SetExecutionMode(ExecutionMode::ORT_SEQUENTIAL);
    session_options.AddConfigEntry(kDirectMlGraphFusionDisablingKey_,
                                   options.is_graph_fusion() ? kConfigDisabled_ : kConfigEnabled_);
  }
  return session_options;
}

std::vector<std::string> InferenceSessionWithOnnxRuntime::AppendExecutionProviders(
    Ort::SessionOptions* session_options, const std::vector<std::string>& providers,
    const InferenceSessionOptions& options) {
  std::vector<std::string> appended;
  for (const auto& provider : providers) {
    try {
      AppendExecutionProvider(*session_options, provider, options);
      appended.push_back(provider);
    } catch (const std::exception& exception) {
      skipped_execution_providers_.push_back(provider + ": " + exception.what());
    }
  }
  return appended;
}

void InferenceSessionWithOnnxRuntime::AppendExecutionProvider(
    Ort::SessionOptions& session_options, const std::string& provider,
    const InferenceSessionOptions& options) {
  if (provider == "cpu") {
    return;
  }
  if (provider == kCoreMlProvider_) {
    AppendCoreMlProvider(session_options, options);
    return;
  }
  if (provider == kDirectMlProvider_) {
    AppendDirectMlProvider(session_options);
    return;
  }
  throw std::invalid_argument("unknown execution provider");
}

void InferenceSessionWithOnnxRuntime::AppendCoreMlProvider(Ort::SessionOptions& session_options,
                                                           const InferenceSessionOptions& options) {
#if defined(PHASE_HAS_COREML_EXECUTION_PROVIDER)
  std::unordered_map<std::string, std::string> coreml_options = {
      {kCoreMlModelFormatKey_, "MLProgram"}, {kCoreMlComputeUnitsKey_, "CPUAndGPU"}};
  if (!options.compiled_model_cache_directory().empty()) {
    const std::filesystem::path& folder = options.compiled_model_cache_directory();
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (!error) {
      coreml_options[kCoreMlModelCacheDirectoryKey_] = core::io::PathTextConverter::Run(folder);
    }
  }
  session_options.AppendExecutionProvider("CoreML", coreml_options);
#else
  static_cast<void>(session_options);
  static_cast<void>(options);
  throw std::runtime_error("the CoreML execution provider exists on Apple platforms only");
#endif
}

void InferenceSessionWithOnnxRuntime::AppendDirectMlProvider(Ort::SessionOptions& session_options) {
#if defined(PHASE_HAS_DML_EXECUTION_PROVIDER)
  const platform::current::GpuAdapter adapter =
      platform::current::HighPerformanceAdapterFinder::Run();
  Ort::ThrowOnError(
      OrtSessionOptionsAppendExecutionProvider_DML(session_options, adapter.enumeration_index()));
  execution_device_ = adapter.description();
#else
  static_cast<void>(session_options);
  throw std::runtime_error("the DirectML execution provider is not in this ONNX Runtime build");
#endif
}

void InferenceSessionWithOnnxRuntime::ReadModelDescription() {
  Ort::AllocatorWithDefaultOptions allocator;
  for (std::size_t index = 0; index < session_.GetInputCount(); ++index) {
    const Ort::AllocatedStringPtr name = session_.GetInputNameAllocated(index, allocator);
    inputs_.push_back(ReadTensorInfo(name.get(), session_.GetInputTypeInfo(index)));
  }
  for (std::size_t index = 0; index < session_.GetOutputCount(); ++index) {
    const Ort::AllocatedStringPtr name = session_.GetOutputNameAllocated(index, allocator);
    outputs_.push_back(ReadTensorInfo(name.get(), session_.GetOutputTypeInfo(index)));
  }
  const Ort::ModelMetadata model_metadata = session_.GetModelMetadata();
  for (const auto& key : model_metadata.GetCustomMetadataMapKeysAllocated(allocator)) {
    const Ort::AllocatedStringPtr value =
        model_metadata.LookupCustomMetadataMapAllocated(key.get(), allocator);
    metadata_[key.get()] = value ? value.get() : "";
  }
}

InferenceTensorInfo InferenceSessionWithOnnxRuntime::ReadTensorInfo(
    const std::string& name, const Ort::TypeInfo& type_info) {
  if (type_info.GetONNXType() != ONNX_TYPE_TENSOR) {
    throw std::runtime_error("The model's input or output '" + name + "' is not a tensor.");
  }
  const Ort::ConstTensorTypeAndShapeInfo tensor_info = type_info.GetTensorTypeAndShapeInfo();
  const std::optional<InferenceElementType> element_type =
      OnnxElementTypeConverter::Run(tensor_info.GetElementType());
  if (!element_type.has_value()) {
    throw std::runtime_error("The model's input or output '" + name +
                             "' has an element type the engine does not exchange.");
  }
  InferenceTensorInfo info;
  info.set_name(name);
  info.set_element_type(*element_type);
  info.set_shape(tensor_info.GetShape());
  return info;
}

const InferenceTensorInfo* InferenceSessionWithOnnxRuntime::FindTensorInfo(
    const std::vector<InferenceTensorInfo>& infos, const std::string& name) {
  for (const auto& info : infos) {
    if (info.name() == name) {
      return &info;
    }
  }
  return nullptr;
}

void InferenceSessionWithOnnxRuntime::RequireCompatible(const InferenceTensorInfo& info,
                                                        const InferenceTensor& tensor) {
  if (tensor.element_type() != info.element_type()) {
    throw std::invalid_argument("The tensor for model input '" + info.name() +
                                "' has a different element type than the model declares.");
  }
  if (tensor.shape().size() != info.shape().size()) {
    throw std::invalid_argument("The tensor for model input '" + info.name() + "' has rank " +
                                std::to_string(tensor.shape().size()) + "; the model expects " +
                                std::to_string(info.shape().size()) + ".");
  }
  for (std::size_t axis = 0; axis < info.shape().size(); ++axis) {
    if (info.shape()[axis] >= 0 && info.shape()[axis] != tensor.shape()[axis]) {
      throw std::invalid_argument("The tensor for model input '" + info.name() + "' has size " +
                                  std::to_string(tensor.shape()[axis]) + " on axis " +
                                  std::to_string(axis) + "; the model expects " +
                                  std::to_string(info.shape()[axis]) + ".");
    }
  }
}

std::vector<InferenceTensor> InferenceSessionWithOnnxRuntime::Run(
    const std::vector<NamedInferenceTensor>& inputs, const std::vector<std::string>& output_names) {
  std::vector<std::string> input_names;
  std::vector<Ort::Value> input_values;
  input_names.reserve(inputs.size());
  input_values.reserve(inputs.size());
  for (const auto& input : inputs) {
    AppendInput(input, &input_names, &input_values);
  }
  RequireEveryInput(input_names);
  return ConvertOutputs(Run(input_names, input_values, CalculateRequestedOutputs(output_names)));
}

std::vector<Ort::Value> InferenceSessionWithOnnxRuntime::Run(
    const std::vector<std::string>& input_names, const std::vector<Ort::Value>& inputs,
    const std::vector<std::string>& output_names) {
  if (input_names.size() != inputs.size()) {
    throw std::invalid_argument("Every model input needs exactly one name.");
  }
  const std::vector<const char*> input_name_pointers = NamePointers(input_names);
  const std::vector<const char*> output_name_pointers = NamePointers(output_names);
  try {
    return session_.Run(Ort::RunOptions{nullptr}, input_name_pointers.data(), inputs.data(),
                        inputs.size(), output_name_pointers.data(), output_name_pointers.size());
  } catch (const Ort::Exception& exception) {
    throw std::runtime_error(std::string("ONNX Runtime failed to run the model: ") +
                             exception.what());
  }
}

void InferenceSessionWithOnnxRuntime::AppendInput(const NamedInferenceTensor& input,
                                                  std::vector<std::string>* input_names,
                                                  std::vector<Ort::Value>* input_values) const {
  const InferenceTensorInfo* info = FindTensorInfo(inputs_, input.name());
  if (info == nullptr) {
    throw std::invalid_argument("The model has no input named '" + input.name() + "'.");
  }
  RequireCompatible(*info, input.tensor());
  if (std::find(input_names->begin(), input_names->end(), input.name()) != input_names->end()) {
    throw std::invalid_argument("The model input '" + input.name() + "' is given twice.");
  }
  input_names->push_back(input.name());
  input_values->push_back(TensorViewCalculator::Run(input.tensor(), memory_info_));
}

void InferenceSessionWithOnnxRuntime::RequireEveryInput(
    const std::vector<std::string>& input_names) const {
  for (const auto& info : inputs_) {
    if (std::find(input_names.begin(), input_names.end(), info.name()) == input_names.end()) {
      throw std::invalid_argument("The model input '" + info.name() + "' is missing.");
    }
  }
}

std::vector<std::string> InferenceSessionWithOnnxRuntime::CalculateRequestedOutputs(
    const std::vector<std::string>& output_names) const {
  std::vector<std::string> requested_outputs = output_names;
  if (requested_outputs.empty()) {
    for (const auto& info : outputs_) {
      requested_outputs.push_back(info.name());
    }
  }
  for (const auto& name : requested_outputs) {
    if (FindTensorInfo(outputs_, name) == nullptr) {
      throw std::invalid_argument("The model has no output named '" + name + "'.");
    }
  }
  return requested_outputs;
}

std::vector<InferenceTensor> InferenceSessionWithOnnxRuntime::ConvertOutputs(
    std::vector<Ort::Value> output_values) {
  std::vector<InferenceTensor> outputs;
  outputs.reserve(output_values.size());
  for (auto& value : output_values) {
    outputs.push_back(OnnxTensorConverter::Run(std::move(value)));
  }
  return outputs;
}

std::vector<const char*> InferenceSessionWithOnnxRuntime::NamePointers(
    const std::vector<std::string>& names) {
  std::vector<const char*> pointers;
  pointers.reserve(names.size());
  for (const auto& name : names) {
    pointers.push_back(name.c_str());
  }
  return pointers;
}

const std::vector<InferenceTensorInfo>& InferenceSessionWithOnnxRuntime::inputs() const {
  return inputs_;
}

const std::vector<InferenceTensorInfo>& InferenceSessionWithOnnxRuntime::outputs() const {
  return outputs_;
}

const std::map<std::string, std::string>& InferenceSessionWithOnnxRuntime::metadata() const {
  return metadata_;
}

const std::vector<std::string>& InferenceSessionWithOnnxRuntime::execution_providers() const {
  return execution_providers_;
}

std::string InferenceSessionWithOnnxRuntime::execution_device() const {
  return execution_device_;
}

std::vector<std::string> InferenceSessionWithOnnxRuntime::skipped_execution_providers() const {
  return skipped_execution_providers_;
}

std::string InferenceSessionWithOnnxRuntime::model_fingerprint() const {
  return model_fingerprint_;
}

const Ort::MemoryInfo& InferenceSessionWithOnnxRuntime::memory_info() const {
  return memory_info_;
}

}  // namespace phase::infrastructure::onnx
