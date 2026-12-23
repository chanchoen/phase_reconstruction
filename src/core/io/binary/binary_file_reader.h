#ifndef CORE_IO_BINARY_BINARY_FILE_READER_H_
#define CORE_IO_BINARY_BINARY_FILE_READER_H_

#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

namespace phase::core::io {

class BinaryFileReader {
 public:
  static std::optional<std::vector<std::uint8_t>> Run(const std::filesystem::path& path);
};

}  // namespace phase::core::io

#endif  // CORE_IO_BINARY_BINARY_FILE_READER_H_
