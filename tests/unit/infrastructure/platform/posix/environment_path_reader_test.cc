#include "infrastructure/platform/posix/environment_path_reader.h"

#include <gtest/gtest.h>

#include <stdlib.h>

#include <filesystem>

namespace phase::infrastructure::platform::posix {

TEST(EnvironmentPathReaderTest, UnsetAndEmptyAreNothing) {
  static constexpr const char* kName = "PHASE_ENVIRONMENT_PATH_READER_TEST";
  ::unsetenv(kName);
  EXPECT_FALSE(EnvironmentPathReader::Run(kName).has_value());
  ::setenv(kName, "", 1);
  EXPECT_FALSE(EnvironmentPathReader::Run(kName).has_value());
  ::setenv(kName, "/models/sam3", 1);
  EXPECT_EQ(EnvironmentPathReader::Run(kName), std::filesystem::path("/models/sam3"));
  ::unsetenv(kName);
}

}  // namespace phase::infrastructure::platform::posix
