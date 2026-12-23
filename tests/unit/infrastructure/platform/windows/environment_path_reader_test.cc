#include "infrastructure/platform/windows/environment_path_reader.h"

#include <gtest/gtest.h>

#include <stdlib.h>

#include <filesystem>

namespace phase::infrastructure::platform::windows {

TEST(EnvironmentPathReaderTest, UnsetAndEmptyAreNothing) {
  static constexpr const char* kName = "PHASE_ENVIRONMENT_PATH_READER_TEST";
  ::_putenv_s(kName, "");
  EXPECT_FALSE(EnvironmentPathReader::Run(kName).has_value());
  ::_putenv_s(kName, "C:\\models\\sam3");
  EXPECT_EQ(EnvironmentPathReader::Run(kName), std::filesystem::path(L"C:\\models\\sam3"));
  ::_putenv_s(kName, "");
}

}  // namespace phase::infrastructure::platform::windows
