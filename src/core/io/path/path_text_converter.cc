#include "core/io/path/path_text_converter.h"

namespace phase::core::io {

std::string PathTextConverter::Run(const std::filesystem::path& path) {
  const std::u8string text = path.u8string();
  return std::string(text.begin(), text.end());
}

std::string PathTextConverter::Generic(const std::filesystem::path& path) {
  const std::u8string text = path.generic_u8string();
  return std::string(text.begin(), text.end());
}

}  // namespace phase::core::io
