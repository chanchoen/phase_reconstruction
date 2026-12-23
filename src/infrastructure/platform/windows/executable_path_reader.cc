#include "infrastructure/platform/windows/executable_path_reader.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <stdexcept>
#include <system_error>
#include <utility>

#include "core/io/path/text_path_converter.h"

namespace phase::infrastructure::platform::windows {

std::optional<std::filesystem::path> ExecutablePathReader::Run(std::string_view program_name) {
  if (program_name.empty() ||
      program_name.find_first_of(kPathSeparators_) != std::string_view::npos ||
      program_name.find('\0') != std::string_view::npos || program_name == "." ||
      program_name == "..") {
    return std::nullopt;
  }
  std::wstring name;
  try {
    name = core::io::TextPathConverter::Run(program_name).native();
  } catch (const std::invalid_argument&) {
    return std::nullopt;
  }
  const std::vector<std::wstring> candidates = CandidateFileNames(name);
  for (const auto& directory_text : SplitList(EnvironmentValue(L"PATH"))) {
    const std::filesystem::path directory(directory_text);
    for (const auto& candidate_name : candidates) {
      const std::filesystem::path candidate = directory / candidate_name;
      if (IsExecutableFile(candidate)) {
        std::error_code error;
        const std::filesystem::path absolute = std::filesystem::absolute(candidate, error);
        return error ? candidate : absolute;
      }
    }
  }
  return std::nullopt;
}

bool ExecutablePathReader::IsExecutableFile(const std::filesystem::path& path) {
  std::error_code error;
  return std::filesystem::is_regular_file(path, error);
}

std::vector<std::wstring> ExecutablePathReader::CandidateFileNames(
    const std::wstring& program_name) {
  if (HasRunnableExtension(LowerCase(program_name))) {
    return {program_name};
  }
  std::wstring extensions = EnvironmentValue(L"PATHEXT");
  if (extensions.empty()) {
    extensions = kDefaultPathExtensions_;
  }
  std::vector<std::wstring> names;
  std::vector<std::wstring> used_extensions;
  for (const auto& extension : SplitList(extensions)) {
    const std::wstring lower_extension = LowerCase(extension);
    if (!IsRunnableExtension(lower_extension) ||
        std::find(used_extensions.begin(), used_extensions.end(), lower_extension) !=
            used_extensions.end()) {
      continue;
    }
    used_extensions.push_back(lower_extension);
    names.push_back(program_name + extension);
  }
  return names;
}

bool ExecutablePathReader::HasRunnableExtension(const std::wstring& lower_name) {
  for (const auto* runnable : kRunnableExtensions_) {
    const std::wstring extension(runnable);
    if (lower_name.size() > extension.size() &&
        lower_name.compare(lower_name.size() - extension.size(), extension.size(), extension) ==
            0) {
      return true;
    }
  }
  return false;
}

bool ExecutablePathReader::IsRunnableExtension(const std::wstring& lower_extension) {
  for (const auto* runnable : kRunnableExtensions_) {
    if (lower_extension == runnable) {
      return true;
    }
  }
  return false;
}

std::vector<std::wstring> ExecutablePathReader::SplitList(const std::wstring& list) {
  std::vector<std::wstring> entries;
  std::size_t begin = 0;
  while (begin <= list.size()) {
    std::size_t end = list.find(L';', begin);
    if (end == std::wstring::npos) {
      end = list.size();
    }
    std::wstring entry = list.substr(begin, end - begin);
    if (entry.size() >= 2 && entry.front() == L'"' && entry.back() == L'"') {
      entry = entry.substr(1, entry.size() - 2);
    }
    if (!entry.empty()) {
      entries.push_back(std::move(entry));
    }
    begin = end + 1;
  }
  return entries;
}

std::wstring ExecutablePathReader::EnvironmentValue(const wchar_t* name) {
  std::wstring value(kInitialEnvironmentCharacters_, L'\0');
  while (true) {
    const DWORD length =
        ::GetEnvironmentVariableW(name, value.data(), static_cast<DWORD>(value.size()));
    if (length == 0) {
      return std::wstring();
    }
    if (length < value.size()) {
      value.resize(length);
      return value;
    }
    value.assign(length, L'\0');
  }
}

std::wstring ExecutablePathReader::LowerCase(std::wstring text) {
  for (auto& character : text) {
    if (character >= L'A' && character <= L'Z') {
      character = static_cast<wchar_t>(character - L'A' + L'a');
    }
  }
  return text;
}

}  // namespace phase::infrastructure::platform::windows
