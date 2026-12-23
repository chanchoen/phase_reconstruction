#include "core/io/json/json_text_converter.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <locale>
#include <sstream>
#include <string>

namespace phase::core::io {

std::string JsonTextConverter::Run(const nlohmann::json& value) {
  return value.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

std::string JsonTextConverter::RunIndented(const nlohmann::ordered_json& value) {
  return value.dump(kIndent_, ' ', false, nlohmann::ordered_json::error_handler_t::replace) + "\n";
}

nlohmann::json JsonTextConverter::Number(double value) {
  if (!std::isfinite(value)) {
    return nullptr;
  }
  if (std::trunc(value) == value && std::fabs(value) < kTwoToThe53_) {
    return static_cast<std::int64_t>(value);
  }
  return value;
}

nlohmann::json JsonTextConverter::FloatNumber(float value) {
  if (!std::isfinite(value)) {
    return nullptr;
  }
  char buffer[kFloatTextBytes_];
  const std::to_chars_result result = std::to_chars(buffer, buffer + kFloatTextBytes_, value);
  std::istringstream parser(std::string(buffer, result.ptr));
  parser.imbue(std::locale::classic());
  double widened = 0.0;
  parser >> widened;
  return Number(widened);
}

}  // namespace phase::core::io
