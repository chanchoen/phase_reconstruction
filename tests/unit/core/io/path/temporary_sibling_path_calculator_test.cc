#include "core/io/path/temporary_sibling_path_calculator.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>

namespace phase::core::io {

TEST(TemporarySiblingPathCalculator, NamesAHiddenSiblingWithTheSameExtension) {
  const std::filesystem::path target = std::filesystem::path("records") / "run.jsonl";
  const std::filesystem::path temporary = TemporarySiblingPathCalculator::Run(target);
  EXPECT_EQ(temporary.parent_path(), target.parent_path());
  EXPECT_EQ(temporary.extension(), ".jsonl");
  const std::string name = temporary.filename().string();
  ASSERT_EQ(name.rfind(".run.tmp-", 0), 0u) << name;
  const std::string suffix = name.substr(9, name.size() - 9 - 6);
  EXPECT_EQ(suffix.size(), 16u) << name;
  EXPECT_EQ(suffix.find_first_not_of("0123456789abcdef"), std::string::npos) << name;
}

TEST(TemporarySiblingPathCalculator, TwoCallsNameDifferentFiles) {
  const std::filesystem::path target = std::filesystem::path("cache") / "views.bin";
  EXPECT_NE(TemporarySiblingPathCalculator::Run(target),
            TemporarySiblingPathCalculator::Run(target));
}

}  // namespace phase::core::io
