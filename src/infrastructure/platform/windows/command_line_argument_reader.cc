#include "infrastructure/platform/windows/command_line_argument_reader.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <shellapi.h>

#include <filesystem>
#include <stdexcept>
#include <system_error>

#include "core/io/path/path_text_converter.h"

namespace phase::infrastructure::platform::windows {

std::vector<std::optional<std::string>> CommandLineArgumentReader::Run(int, char**) {
  int wide_count = 0;
  wchar_t** wide_arguments = ::CommandLineToArgvW(::GetCommandLineW(), &wide_count);
  if (wide_arguments == nullptr) {
    throw std::runtime_error("The command line could not be read.");
  }
  std::vector<std::wstring> wide;
  for (int index = 1; index < wide_count; ++index) {
    wide.emplace_back(wide_arguments[index]);
  }
  ::LocalFree(wide_arguments);
  std::vector<std::optional<std::string>> result;
  result.reserve(wide.size());
  for (const auto& argument : wide) {
    result.push_back(TextOf(argument));
  }
  return result;
}

std::optional<std::string> CommandLineArgumentReader::TextOf(const std::wstring& argument) {
  try {
    return core::io::PathTextConverter::Run(std::filesystem::path(argument));
  } catch (const std::system_error&) {
    return std::nullopt;
  }
}

}  // namespace phase::infrastructure::platform::windows
