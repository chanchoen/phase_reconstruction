#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_PROCESS_COMMAND_LINE_CONVERTER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_PROCESS_COMMAND_LINE_CONVERTER_H_

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace phase::infrastructure::platform::windows {

class ProcessCommandLineConverter {
 public:
  static std::wstring Run(const std::filesystem::path& executable,
                          const std::vector<std::string>& arguments);

  static constexpr std::size_t kMaxCommandLineCharacters_ = 32766;

 private:
  static void AppendQuotedArgument(std::wstring_view argument, std::wstring* command_line);
  static std::wstring WideTextFromUtf8(std::string_view text);
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_PROCESS_COMMAND_LINE_CONVERTER_H_
