#include "core/io/path/text_path_converter.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <stdexcept>
#include <string>

namespace phase::core::io {

#if defined(_WIN32)
TEST(TextPathConverterTest, ReadsUtf8RatherThanTheAnsiCodePageOnWindows) {
  EXPECT_EQ(TextPathConverter::Run("\xED\x85\x8C\\a \xF0\x9F\x8E\xA5.mp4").native(),
            std::wstring(L"\xD14C\\a \xD83C\xDFA5.mp4"));
  EXPECT_EQ(TextPathConverter::Run("C:/plain/path.mp4").native(),
            std::wstring(L"C:/plain/path.mp4"));
  EXPECT_THROW(TextPathConverter::Run("\xFF\xFE"), std::invalid_argument);
  EXPECT_THROW(TextPathConverter::Run("\xED\xA0\x80"), std::invalid_argument);
}
#else
TEST(TextPathConverterTest, KeepsNativeBytesOnPosix) {
  const std::string bytes("raw \xFF\xFE bytes/\xED\x85\x8C");
  EXPECT_EQ(TextPathConverter::Run(bytes).native(), bytes);
}
#endif

}  // namespace phase::core::io
