#include "core/io/binary/binary_file_reader.h"

#include <fstream>
#include <iterator>

namespace phase::core::io {

std::optional<std::vector<std::uint8_t>> BinaryFileReader::Run(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return std::nullopt;
  }
  std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),
                                  std::istreambuf_iterator<char>());
  if (file.bad()) {
    return std::nullopt;
  }
  return bytes;
}

}  // namespace phase::core::io
