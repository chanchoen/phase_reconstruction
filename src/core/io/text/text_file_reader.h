#ifndef CORE_IO_TEXT_TEXT_FILE_READER_H_
#define CORE_IO_TEXT_TEXT_FILE_READER_H_

#include <filesystem>
#include <optional>
#include <string>

namespace phase::core::io {

class TextFileReader {
 public:
  static std::optional<std::string> Run(const std::filesystem::path& path);
};

}  // namespace phase::core::io

#endif  // CORE_IO_TEXT_TEXT_FILE_READER_H_
