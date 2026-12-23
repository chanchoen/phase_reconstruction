#include "core/io/path/relative_path_calculator.h"

#include "core/io/path/path_text_converter.h"

namespace phase::core::io {

std::optional<std::string> RelativePathCalculator::Run(const std::filesystem::path& path,
                                                       const std::filesystem::path& directory) {
  const std::filesystem::path relative =
      path.is_relative() && directory.is_absolute()
          ? path.lexically_normal()
          : path.lexically_relative(directory).lexically_normal();
  if (relative.empty() || relative == "." || *relative.begin() == "..") {
    return std::nullopt;
  }
  return PathTextConverter::Generic(relative);
}

}  // namespace phase::core::io
