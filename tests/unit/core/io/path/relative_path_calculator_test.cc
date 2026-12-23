#include "core/io/path/relative_path_calculator.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <string>

#include "core/io/path/text_path_converter.h"

namespace phase::core::io {

TEST(RelativePathCalculatorTest, NamesPathsInsideTheDirectoryWithForwardSlashes) {
  const std::filesystem::path root = std::filesystem::temp_directory_path() / "phase_relative";
  EXPECT_EQ(RelativePathCalculator::Run(root / "frames" / "a.png", root / "frames"),
            std::optional<std::string>("a.png"));
  EXPECT_EQ(RelativePathCalculator::Run(root / "frames" / "left" / "a.png", root / "frames"),
            std::optional<std::string>("left/a.png"));
  EXPECT_EQ(RelativePathCalculator::Run(root / "frames" / "." / "b.png", root / "frames"),
            std::optional<std::string>("b.png"));
  EXPECT_EQ(RelativePathCalculator::Run(std::filesystem::path("frames") / "c.png", "frames"),
            std::optional<std::string>("c.png"));
}

TEST(RelativePathCalculatorTest, TakesRelativePathsAsRelativeToAnAbsoluteDirectory) {
  const std::filesystem::path root = std::filesystem::temp_directory_path() / "phase_relative";
  EXPECT_EQ(RelativePathCalculator::Run(std::filesystem::path("left") / "a.png", root),
            std::optional<std::string>("left/a.png"));
  EXPECT_EQ(RelativePathCalculator::Run(std::filesystem::path("..") / "a.png", root), std::nullopt);
}

TEST(RelativePathCalculatorTest, RejectsTheDirectoryItselfAndPathsOutsideIt) {
  const std::filesystem::path root = std::filesystem::temp_directory_path() / "phase_relative";
  EXPECT_EQ(RelativePathCalculator::Run(root / "other" / "a.png", root / "frames"), std::nullopt);
  EXPECT_EQ(RelativePathCalculator::Run(root / "frames", root / "frames"), std::nullopt);
  EXPECT_EQ(RelativePathCalculator::Run(root / "frames" / ".." / "a.png", root / "frames"),
            std::nullopt);
}

TEST(RelativePathCalculatorTest, KeepsUtf8Names) {
  const std::string name = "\xEB\x8F\x84\xEA\xB5\xAC.png";
  const std::filesystem::path root = std::filesystem::temp_directory_path() / "phase_relative";
  EXPECT_EQ(RelativePathCalculator::Run(root / TextPathConverter::Run(name), root),
            std::optional<std::string>(name));
}

}  // namespace phase::core::io
