#ifndef INFRASTRUCTURE_ONNX_ONNX_MODEL_FINGERPRINT_CALCULATOR_H_
#define INFRASTRUCTURE_ONNX_ONNX_MODEL_FINGERPRINT_CALCULATOR_H_

#include <map>
#include <string>

namespace phase::infrastructure::onnx {

class OnnxModelFingerprintCalculator {
 public:
  static std::string Run(const std::string& weights_blake3,
                         const std::map<std::string, std::string>& metadata,
                         const std::string& runtime_version);

 private:
  static std::string MetadataValue(const std::map<std::string, std::string>& metadata,
                                   const std::string& key);

  static constexpr const char* kModelIdKey_ = "phasetransition.model_id";
  static constexpr const char* kContractVersionKey_ = "phasetransition.contract_version";
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_ONNX_MODEL_FINGERPRINT_CALCULATOR_H_
