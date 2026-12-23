#include "core/io/text/lower_case_text_converter.h"

#include <cctype>

namespace phase::core::io {

std::string LowerCaseTextConverter::Run(std::string_view text) {
  std::string lowered(text);
  for (char& letter : lowered) {
    letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
  }
  return lowered;
}

}  // namespace phase::core::io
