#include "infrastructure/onnx/onnx_environment.h"

namespace phase::infrastructure::onnx {

OnnxEnvironment::OnnxEnvironment(const OnnxEnvironmentSettings& settings)
    : env_(ConvertLoggingLevel(settings.logging_level()), kLogIdentifier_),
      logging_level_(settings.logging_level()) {
  env_.UpdateEnvWithCustomLogLevel(ConvertLoggingLevel(settings.logging_level()));
  env_.DisableTelemetryEvents();
}

std::string OnnxEnvironment::runtime_version() {
  return Ort::GetVersionString();
}

OrtLoggingLevel OnnxEnvironment::ConvertLoggingLevel(OnnxLoggingLevel logging_level) {
  switch (logging_level) {
    case OnnxLoggingLevel::kVerbose:
      return ORT_LOGGING_LEVEL_VERBOSE;
    case OnnxLoggingLevel::kInfo:
      return ORT_LOGGING_LEVEL_INFO;
    case OnnxLoggingLevel::kWarning:
      return ORT_LOGGING_LEVEL_WARNING;
    case OnnxLoggingLevel::kError:
      return ORT_LOGGING_LEVEL_ERROR;
    case OnnxLoggingLevel::kFatal:
      return ORT_LOGGING_LEVEL_FATAL;
  }
  return ORT_LOGGING_LEVEL_WARNING;
}

OnnxLoggingLevel OnnxEnvironmentSettings::logging_level() const {
  return logging_level_;
}

void OnnxEnvironmentSettings::set_logging_level(OnnxLoggingLevel logging_level) {
  logging_level_ = logging_level;
}

Ort::Env& OnnxEnvironment::env() {
  return env_;
}

OnnxLoggingLevel OnnxEnvironment::logging_level() const {
  return logging_level_;
}

}  // namespace phase::infrastructure::onnx
