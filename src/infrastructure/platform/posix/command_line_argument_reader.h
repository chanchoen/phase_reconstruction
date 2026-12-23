#ifndef INFRASTRUCTURE_PLATFORM_POSIX_COMMAND_LINE_ARGUMENT_READER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_COMMAND_LINE_ARGUMENT_READER_H_

#include <optional>
#include <string>
#include <vector>

namespace phase::infrastructure::platform::posix {

class CommandLineArgumentReader {
 public:
  static std::vector<std::optional<std::string>> Run(int argument_count, char** arguments);
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_COMMAND_LINE_ARGUMENT_READER_H_
