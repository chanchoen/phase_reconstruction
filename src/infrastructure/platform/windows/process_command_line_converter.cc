#include "infrastructure/platform/windows/process_command_line_converter.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <climits>
#include <stdexcept>

namespace phase::infrastructure::platform::windows {

std::wstring ProcessCommandLineConverter::Run(const std::filesystem::path& executable,
                                              const std::vector<std::string>& arguments) {
  const std::wstring& program = executable.native();
  if (program.find(L'"') != std::wstring::npos || program.find(L'\0') != std::wstring::npos) {
    throw std::invalid_argument("The program path must not contain '\"' or NUL characters.");
  }
  std::wstring command_line;
  command_line.push_back(L'"');
  command_line += program;
  command_line.push_back(L'"');
  for (const auto& argument : arguments) {
    command_line.push_back(L' ');
    AppendQuotedArgument(WideTextFromUtf8(argument), &command_line);
    if (command_line.size() > kMaxCommandLineCharacters_) {
      break;
    }
  }
  if (command_line.size() > kMaxCommandLineCharacters_) {
    throw std::invalid_argument("The command line is longer than the " +
                                std::to_string(kMaxCommandLineCharacters_) +
                                " characters Windows accepts.");
  }
  return command_line;
}

void ProcessCommandLineConverter::AppendQuotedArgument(std::wstring_view argument,
                                                       std::wstring* command_line) {
  if (!argument.empty() && argument.find_first_of(L" \t\n\v\"") == std::wstring_view::npos) {
    command_line->append(argument);
    return;
  }
  command_line->push_back(L'"');
  std::size_t at = 0;
  while (true) {
    std::size_t backslash_count = 0;
    while (at < argument.size() && argument[at] == L'\\') {
      ++backslash_count;
      ++at;
    }
    if (at == argument.size()) {
      command_line->append(backslash_count * 2, L'\\');
      break;
    }
    if (argument[at] == L'"') {
      command_line->append(backslash_count * 2 + 1, L'\\');
    } else {
      command_line->append(backslash_count, L'\\');
    }
    command_line->push_back(argument[at]);
    ++at;
  }
  command_line->push_back(L'"');
}

std::wstring ProcessCommandLineConverter::WideTextFromUtf8(std::string_view text) {
  if (text.find('\0') != std::string_view::npos) {
    throw std::invalid_argument("A program argument contains a NUL character.");
  }
  if (text.empty()) {
    return std::wstring();
  }
  if (text.size() > static_cast<std::size_t>(INT_MAX)) {
    throw std::invalid_argument("A program argument is too long.");
  }
  const int byte_count = static_cast<int>(text.size());
  const int wide_count =
      ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), byte_count, nullptr, 0);
  if (wide_count <= 0) {
    throw std::invalid_argument("A program argument is not valid UTF-8.");
  }
  std::wstring wide(static_cast<std::size_t>(wide_count), L'\0');
  ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), byte_count, wide.data(),
                        wide_count);
  return wide;
}

}  // namespace phase::infrastructure::platform::windows
