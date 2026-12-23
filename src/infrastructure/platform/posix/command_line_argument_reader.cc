#include "infrastructure/platform/posix/command_line_argument_reader.h"

namespace phase::infrastructure::platform::posix {

std::vector<std::optional<std::string>> CommandLineArgumentReader::Run(int argument_count,
                                                                       char** arguments) {
  std::vector<std::optional<std::string>> result;
  for (int index = 1; index < argument_count; ++index) {
    result.emplace_back(std::string(arguments[index]));
  }
  return result;
}

}  // namespace phase::infrastructure::platform::posix
