#include "infrastructure/platform/windows/command_line_argument_reader.h"

#include <gtest/gtest.h>

#include <stdlib.h>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace phase::infrastructure::platform::windows {

TEST(CommandLineArgumentReaderTest, ReadsTheArgumentsOfThisProcessAsText) {
  const std::vector<std::optional<std::string>> read = CommandLineArgumentReader::Run(0, nullptr);
  ASSERT_EQ(read.size(), static_cast<std::size_t>(__argc > 0 ? __argc - 1 : 0));
  for (const auto& argument : read) {
    EXPECT_TRUE(argument.has_value());
  }
}

}  // namespace phase::infrastructure::platform::windows
