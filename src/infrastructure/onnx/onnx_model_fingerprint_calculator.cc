#include "infrastructure/onnx/onnx_model_fingerprint_calculator.h"

#include "core/io/json/json_text_converter.h"

namespace phase::infrastructure::onnx {

std::string OnnxModelFingerprintCalculator::Run(const std::string& weights_blake3,
                                                const std::map<std::string, std::string>& metadata,
                                                const std::string& runtime_version) {
  nlohmann::json fingerprint = nlohmann::json::object();
  fingerprint["export_contract_version"] = MetadataValue(metadata, kContractVersionKey_);
  fingerprint["id"] = MetadataValue(metadata, kModelIdKey_);
  fingerprint["runtime"] = "onnxruntime " + runtime_version;
  fingerprint["weights_blake3"] = weights_blake3;
  return core::io::JsonTextConverter::Run(fingerprint);
}

std::string OnnxModelFingerprintCalculator::MetadataValue(
    const std::map<std::string, std::string>& metadata, const std::string& key) {
  const std::map<std::string, std::string>::const_iterator found = metadata.find(key);
  return found == metadata.end() ? std::string() : found->second;
}

}  // namespace phase::infrastructure::onnx
