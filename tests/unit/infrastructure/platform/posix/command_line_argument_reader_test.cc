#include "infrastructure/platform/posix/command_line_argument_reader.h"

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace phase::infrastructure::platform::posix {

TEST(CommandLineArgumentReaderTest, ReturnsEveryArgumentAfterTheProgramName) {
  std::string program = "phase_benchmark";
  std::string first = "--scene";
  std::string second = "/data/\xec\x9e\xa5\xeb\xa9\xb4";
  std::vector<char*> arguments = {program.data(), first.data(), second.data()};
  const std::vector<std::optional<std::string>> read =
      CommandLineArgumentReader::Run(static_cast<int>(arguments.size()), arguments.data());
  ASSERT_EQ(read.size(), 2u);
  EXPECT_EQ(read[0], first);
  EXPECT_EQ(read[1], second);
}

TEST(CommandLineArgumentReaderTest, OnlyTheProgramNameIsNoArgument) {
  std::string program = "phase_benchmark";
  std::vector<char*> arguments = {program.data()};
  EXPECT_TRUE(CommandLineArgumentReader::Run(1, arguments.data()).empty());
}

}  // namespace phase::infrastructure::platform::posix
