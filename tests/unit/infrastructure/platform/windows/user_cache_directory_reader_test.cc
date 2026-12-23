#include "infrastructure/platform/windows/user_cache_directory_reader.h"

#include <gtest/gtest.h>

#include <stdlib.h>

#include <filesystem>
#include <optional>
#include <string>

namespace phase::infrastructure::platform::windows {

class UserCacheDirectoryReaderTest : public ::testing::Test {
 protected:
  void SetUp() override {
    const wchar_t* value = ::_wgetenv(L"LOCALAPPDATA");
    if (value != nullptr) {
      saved_local_app_data_ = std::wstring(value);
    }
  }

  void TearDown() override {
    ::_wputenv_s(L"LOCALAPPDATA",
                 saved_local_app_data_.has_value() ? saved_local_app_data_->c_str() : L"");
  }

  std::optional<std::wstring> saved_local_app_data_;
};

TEST_F(UserCacheDirectoryReaderTest, PlacesACacheFolderUnderTheApplicationFolder) {
  ::_wputenv_s(L"LOCALAPPDATA", L"C:\\Users\\phase_tester\\AppData\\Local");
  const std::filesystem::path expected =
      L"C:\\Users\\phase_tester\\AppData\\Local\\PhaseTransition\\Cache";
  EXPECT_EQ(UserCacheDirectoryReader::Run(), expected);
}

TEST_F(UserCacheDirectoryReaderTest, KeepsNonAsciiLocalAppDataPaths) {
  ::_wputenv_s(L"LOCALAPPDATA", L"C:\\Users\\\xD14C\xC2A4\xD130\\AppData\\Local");
  EXPECT_EQ(UserCacheDirectoryReader::Run(),
            std::filesystem::path(L"C:\\Users\\\xD14C\xC2A4\xD130\\AppData\\Local") /
                UserCacheDirectoryReader::kApplicationFolder_ / L"Cache");
}

TEST_F(UserCacheDirectoryReaderTest, WithoutLocalAppDataThereIsNoCacheFolder) {
  ::_wputenv_s(L"LOCALAPPDATA", L"");
  EXPECT_FALSE(UserCacheDirectoryReader::Run().has_value());
}

}  // namespace phase::infrastructure::platform::windows
