#ifndef CORE_IO_JSON_JSON_TEXT_CONVERTER_H_
#define CORE_IO_JSON_JSON_TEXT_CONVERTER_H_

#include <cstddef>
#include <string>

#include "wrapped_external/json_include.h"

namespace phase::core::io {

class JsonTextConverter {
 public:
  static std::string Run(const nlohmann::json& value);
  static std::string RunIndented(const nlohmann::ordered_json& value);

  static nlohmann::json Number(double value);
  static nlohmann::json FloatNumber(float value);

 private:
  static constexpr double kTwoToThe53_ = 9007199254740992.0;
  static constexpr std::size_t kFloatTextBytes_ = 32;
  static constexpr int kIndent_ = 2;
};

}  // namespace phase::core::io

#endif  // CORE_IO_JSON_JSON_TEXT_CONVERTER_H_
