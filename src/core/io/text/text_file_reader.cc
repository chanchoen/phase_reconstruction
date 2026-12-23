#include "core/io/text/text_file_reader.h"

#include <fstream>
#include <iterator>

namespace phase::core::io {

std::optional<std::string> TextFileReader::Run(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return std::nullopt;
  }
  std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  if (file.bad()) {
    return std::nullopt;
  }
  return text;
}

}  // namespace phase::core::io
