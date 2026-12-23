#ifndef CORE_IO_TEXT_LOWER_CASE_TEXT_CONVERTER_H_
#define CORE_IO_TEXT_LOWER_CASE_TEXT_CONVERTER_H_

#include <string>
#include <string_view>

namespace phase::core::io {

class LowerCaseTextConverter {
 public:
  static std::string Run(std::string_view text);
};

}  // namespace phase::core::io

#endif  // CORE_IO_TEXT_LOWER_CASE_TEXT_CONVERTER_H_
