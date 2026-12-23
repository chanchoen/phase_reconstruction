#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_EXECUTABLE_PATH_READER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_EXECUTABLE_PATH_READER_H_

#include <array>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace phase::infrastructure::platform::windows {

class ExecutablePathReader {
 public:
  static std::optional<std::filesystem::path> Run(std::string_view program_name);
  static bool IsExecutableFile(const std::filesystem::path& path);

 private:
  static std::vector<std::wstring> CandidateFileNames(const std::wstring& program_name);
  static bool HasRunnableExtension(const std::wstring& lower_name);
  static bool IsRunnableExtension(const std::wstring& lower_extension);
  static std::vector<std::wstring> SplitList(const std::wstring& list);
  static std::wstring EnvironmentValue(const wchar_t* name);
  static std::wstring LowerCase(std::wstring text);

  static constexpr std::array<const wchar_t*, 2> kRunnableExtensions_ = {L".exe", L".com"};
  static constexpr const wchar_t* kDefaultPathExtensions_ = L".COM;.EXE;.BAT;.CMD";
  static constexpr const char* kPathSeparators_ = "/\\:";
  static constexpr std::size_t kInitialEnvironmentCharacters_ = 256;
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_EXECUTABLE_PATH_READER_H_
