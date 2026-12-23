#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_COMMAND_LINE_ARGUMENT_READER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_COMMAND_LINE_ARGUMENT_READER_H_

#include <optional>
#include <string>
#include <vector>

namespace phase::infrastructure::platform::windows {

class CommandLineArgumentReader {
 public:
  static std::vector<std::optional<std::string>> Run(int argument_count, char** arguments);

 private:
  static std::optional<std::string> TextOf(const std::wstring& argument);
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_COMMAND_LINE_ARGUMENT_READER_H_
