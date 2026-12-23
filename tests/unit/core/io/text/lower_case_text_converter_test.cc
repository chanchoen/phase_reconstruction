#include "core/io/text/lower_case_text_converter.h"

#include <gtest/gtest.h>

namespace phase::core::io {

TEST(LowerCaseTextConverterTest, LowersAsciiLettersAndKeepsEverythingElse) {
  EXPECT_EQ(LowerCaseTextConverter::Run(".PLY"), ".ply");
  EXPECT_EQ(LowerCaseTextConverter::Run("Floor 1-A"), "floor 1-a");
  EXPECT_EQ(LowerCaseTextConverter::Run(""), "");
}

}  // namespace phase::core::io
