#include "infrastructure/onnx/onnx_execution_provider_list_calculator.h"

#include <algorithm>
#include <cctype>
#include <optional>

namespace phase::infrastructure::onnx {

OnnxExecutionProviderList OnnxExecutionProviderListCalculator::Run(
    const std::vector<std::string>& requested, const std::vector<std::string>& available) {
  OnnxExecutionProviderList list;
  bool reached_cpu = false;
  for (const auto& entry : requested.empty() ? PlatformDefault() : requested) {
    const std::string name = NormalizeName(entry);
    const std::optional<std::string> skip_reason =
        FindSkipReason(entry, name, list.resolved(), reached_cpu, available);
    if (skip_reason.has_value()) {
      list.skipped().push_back(*skip_reason);
      continue;
    }
    reached_cpu = reached_cpu || name == kCpuProvider_;
    list.resolved().push_back(name);
  }
  if (!reached_cpu) {
    list.resolved().push_back(kCpuProvider_);
  }
  return list;
}

std::optional<std::string> OnnxExecutionProviderListCalculator::FindSkipReason(
    const std::string& entry, const std::string& name, const std::vector<std::string>& resolved,
    bool reached_cpu, const std::vector<std::string>& available) {
  if (RuntimeName(name).empty()) {
    return entry + ": unknown execution provider";
  }
  if (reached_cpu) {
    return name + ": listed after cpu";
  }
  if (std::find(resolved.begin(), resolved.end(), name) != resolved.end()) {
    return name + ": listed twice";
  }
  if (name != kCpuProvider_ &&
      std::find(available.begin(), available.end(), RuntimeName(name)) == available.end()) {
    return name + ": not in this ONNX Runtime build";
  }
  return std::nullopt;
}

std::vector<std::string> OnnxExecutionProviderListCalculator::PlatformDefault() {
#if defined(PHASE_HAS_COREML_EXECUTION_PROVIDER)
  return {"coreml", "cpu"};
#elif defined(PHASE_HAS_DML_EXECUTION_PROVIDER)
  return {"dml", "cpu"};
#else
  return {"cpu"};
#endif
}

std::string OnnxExecutionProviderListCalculator::RuntimeName(const std::string& engine_name) {
  for (const auto& provider : kProviderNames_) {
    if (engine_name == provider.engine_name) {
      return provider.runtime_name;
    }
  }
  return "";
}

std::string OnnxExecutionProviderListCalculator::EngineName(const std::string& runtime_name) {
  for (const auto& provider : kProviderNames_) {
    if (runtime_name == provider.runtime_name) {
      return provider.engine_name;
    }
  }
  return "";
}

std::string OnnxExecutionProviderListCalculator::NormalizeName(const std::string& name) {
  std::string normalized;
  normalized.reserve(name.size());
  for (const auto& character : name) {
    normalized.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(character))));
  }
  return normalized == "directml" ? "dml" : normalized;
}

const std::vector<std::string>& OnnxExecutionProviderList::resolved() const {
  return resolved_;
}

std::vector<std::string>& OnnxExecutionProviderList::resolved() {
  return resolved_;
}

void OnnxExecutionProviderList::set_resolved(const std::vector<std::string>& resolved) {
  resolved_ = resolved;
}

const std::vector<std::string>& OnnxExecutionProviderList::skipped() const {
  return skipped_;
}

std::vector<std::string>& OnnxExecutionProviderList::skipped() {
  return skipped_;
}

void OnnxExecutionProviderList::set_skipped(const std::vector<std::string>& skipped) {
  skipped_ = skipped;
}

}  // namespace phase::infrastructure::onnx
