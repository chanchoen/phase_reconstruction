#include "core/io/path/text_path_converter.h"

#include <stdexcept>
#include <string>
#include <system_error>

namespace phase::core::io {

std::filesystem::path TextPathConverter::Run(std::string_view text) {
  try {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
  } catch (const std::system_error&) {
    throw std::invalid_argument("The path is not valid UTF-8.");
  }
}

}  // namespace phase::core::io
