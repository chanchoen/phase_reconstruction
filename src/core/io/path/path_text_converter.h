#ifndef CORE_IO_PATH_PATH_TEXT_CONVERTER_H_
#define CORE_IO_PATH_PATH_TEXT_CONVERTER_H_

#include <filesystem>
#include <string>

namespace phase::core::io {

class PathTextConverter {
 public:
  static std::string Run(const std::filesystem::path& path);
  static std::string Generic(const std::filesystem::path& path);
};

}  // namespace phase::core::io

#endif  // CORE_IO_PATH_PATH_TEXT_CONVERTER_H_
