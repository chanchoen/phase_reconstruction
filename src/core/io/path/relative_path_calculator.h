#ifndef CORE_IO_PATH_RELATIVE_PATH_CALCULATOR_H_
#define CORE_IO_PATH_RELATIVE_PATH_CALCULATOR_H_

#include <filesystem>
#include <optional>
#include <string>

namespace phase::core::io {

class RelativePathCalculator {
 public:
  static std::optional<std::string> Run(const std::filesystem::path& path,
                                        const std::filesystem::path& directory);
};

}  // namespace phase::core::io

#endif  // CORE_IO_PATH_RELATIVE_PATH_CALCULATOR_H_
