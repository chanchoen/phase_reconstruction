#ifndef INFRASTRUCTURE_ONNX_ONNX_EXECUTION_PROVIDER_LIST_CALCULATOR_H_
#define INFRASTRUCTURE_ONNX_ONNX_EXECUTION_PROVIDER_LIST_CALCULATOR_H_

#include <optional>
#include <string>
#include <vector>

namespace phase::infrastructure::onnx {

class OnnxExecutionProviderList {
 public:
  const std::vector<std::string>& resolved() const;
  std::vector<std::string>& resolved();
  void set_resolved(const std::vector<std::string>& resolved);
  const std::vector<std::string>& skipped() const;
  std::vector<std::string>& skipped();
  void set_skipped(const std::vector<std::string>& skipped);

 private:
  std::vector<std::string> resolved_;
  std::vector<std::string> skipped_;
};

class OnnxExecutionProviderListCalculator {
 public:
  static OnnxExecutionProviderList Run(const std::vector<std::string>& requested,
                                       const std::vector<std::string>& available);

  static std::vector<std::string> PlatformDefault();

  static std::string RuntimeName(const std::string& engine_name);
  static std::string EngineName(const std::string& runtime_name);

 private:
  static std::optional<std::string> FindSkipReason(const std::string& entry,
                                                   const std::string& name,
                                                   const std::vector<std::string>& resolved,
                                                   bool reached_cpu,
                                                   const std::vector<std::string>& available);
  static std::string NormalizeName(const std::string& name);

  static constexpr const char* kCpuProvider_ = "cpu";

  struct ProviderName {
    const char* engine_name;
    const char* runtime_name;
  };
  static constexpr ProviderName kProviderNames_[] = {{"coreml", "CoreMLExecutionProvider"},
                                                     {"dml", "DmlExecutionProvider"},
                                                     {"cpu", "CPUExecutionProvider"}};
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_ONNX_EXECUTION_PROVIDER_LIST_CALCULATOR_H_
