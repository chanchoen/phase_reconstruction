#ifndef INFRASTRUCTURE_ONNX_ONNX_ENVIRONMENT_H_
#define INFRASTRUCTURE_ONNX_ONNX_ENVIRONMENT_H_

#include <string>

#include "wrapped_external/onnxruntime_include.h"

namespace phase::infrastructure::onnx {

enum class OnnxLoggingLevel { kVerbose, kInfo, kWarning, kError, kFatal };

class OnnxEnvironmentSettings {
 public:
  OnnxLoggingLevel logging_level() const;
  void set_logging_level(OnnxLoggingLevel logging_level);

 private:
  OnnxLoggingLevel logging_level_ = OnnxLoggingLevel::kWarning;
};

class OnnxEnvironment {
 public:
  explicit OnnxEnvironment(const OnnxEnvironmentSettings& settings);

  OnnxEnvironment(const OnnxEnvironment&) = delete;
  OnnxEnvironment& operator=(const OnnxEnvironment&) = delete;

  Ort::Env& env();
  OnnxLoggingLevel logging_level() const;

  static std::string runtime_version();

 private:
  static OrtLoggingLevel ConvertLoggingLevel(OnnxLoggingLevel logging_level);

  static constexpr const char* kLogIdentifier_ = "phasetransition";

  Ort::Env env_;
  const OnnxLoggingLevel logging_level_;
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_ONNX_ENVIRONMENT_H_
