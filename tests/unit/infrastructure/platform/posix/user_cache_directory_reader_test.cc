#include "infrastructure/platform/posix/user_cache_directory_reader.h"

#include <gtest/gtest.h>

#include <stdlib.h>

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>

namespace phase::infrastructure::platform::posix {

class UserCacheDirectoryReaderTest : public ::testing::Test {
 protected:
  void SetUp() override {
    saved_home_ = Read("HOME");
    saved_xdg_cache_home_ = Read("XDG_CACHE_HOME");
    ::unsetenv("XDG_CACHE_HOME");
  }

  void TearDown() override {
    Restore("HOME", saved_home_);
    Restore("XDG_CACHE_HOME", saved_xdg_cache_home_);
  }

  static std::optional<std::string> Read(const char* name) {
    const char* value = std::getenv(name);
    return value == nullptr ? std::nullopt : std::optional<std::string>(value);
  }

  static void Restore(const char* name, const std::optional<std::string>& value) {
    if (value.has_value()) {
      ::setenv(name, value->c_str(), 1);
    } else {
      ::unsetenv(name);
    }
  }

  std::optional<std::string> saved_home_;
  std::optional<std::string> saved_xdg_cache_home_;
};

TEST_F(UserCacheDirectoryReaderTest, PlacesTheApplicationFolderUnderTheHomeCache) {
  ::setenv("HOME", "/home/phase_tester", 1);
#if defined(__APPLE__)
  const std::filesystem::path expected = "/home/phase_tester/Library/Caches/PhaseTransition";
#else
  const std::filesystem::path expected = "/home/phase_tester/.cache/PhaseTransition";
#endif
  EXPECT_EQ(UserCacheDirectoryReader::Run(), expected);
  EXPECT_EQ(UserCacheDirectoryReader::Run()->filename(),
            UserCacheDirectoryReader::kApplicationFolder_);
}

TEST_F(UserCacheDirectoryReaderTest, WithoutHomeThereIsNoCacheFolder) {
  ::unsetenv("HOME");
  EXPECT_FALSE(UserCacheDirectoryReader::Run().has_value());
  ::setenv("HOME", "", 1);
  EXPECT_FALSE(UserCacheDirectoryReader::Run().has_value());
}

TEST_F(UserCacheDirectoryReaderTest, AnAbsoluteXdgCacheHomeWinsOnlyOutsideMacos) {
  ::setenv("HOME", "/home/phase_tester", 1);
  ::setenv("XDG_CACHE_HOME", "/var/cache/phase_tester", 1);
#if defined(__APPLE__)
  EXPECT_EQ(UserCacheDirectoryReader::Run(),
            std::filesystem::path("/home/phase_tester/Library/Caches/PhaseTransition"));
#else
  EXPECT_EQ(UserCacheDirectoryReader::Run(),
            std::filesystem::path("/var/cache/phase_tester/PhaseTransition"));
#endif
}

TEST_F(UserCacheDirectoryReaderTest, ARelativeXdgCacheHomeIsIgnored) {
  ::setenv("HOME", "/home/phase_tester", 1);
  ::setenv("XDG_CACHE_HOME", "relative/cache", 1);
#if defined(__APPLE__)
  const std::filesystem::path expected = "/home/phase_tester/Library/Caches/PhaseTransition";
#else
  const std::filesystem::path expected = "/home/phase_tester/.cache/PhaseTransition";
#endif
  EXPECT_EQ(UserCacheDirectoryReader::Run(), expected);
}

}  // namespace phase::infrastructure::platform::posix
