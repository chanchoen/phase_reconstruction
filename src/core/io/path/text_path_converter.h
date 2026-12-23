#ifndef CORE_IO_PATH_TEXT_PATH_CONVERTER_H_
#define CORE_IO_PATH_TEXT_PATH_CONVERTER_H_

#include <filesystem>
#include <string_view>

namespace phase::core::io {

class TextPathConverter {
 public:
  static std::filesystem::path Run(std::string_view text);
};

}  // namespace phase::core::io

#endif  // CORE_IO_PATH_TEXT_PATH_CONVERTER_H_
