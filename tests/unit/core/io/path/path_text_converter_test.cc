#include "core/io/path/path_text_converter.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>

#include "core/io/path/text_path_converter.h"

namespace phase::core::io {

TEST(PathTextConverterTest, RoundTripsAsciiAndUtf8NamesWithTextPathConverter) {
  for (const auto& text :
       {std::string("frames out/frame_%06d.jpg"), std::string("phase video 100% \xED\x85\x8C"),
        std::string("\xEB\x8F\x84\xEA\xB5\xAC \xF0\x9F\x8E\xA5.mp4")}) {
    EXPECT_EQ(PathTextConverter::Run(TextPathConverter::Run(text)), text);
  }
}

TEST(PathTextConverterTest, GenericTextSeparatesWithSlashesAndKeepsUtf8) {
  const std::filesystem::path path =
      TextPathConverter::Run("models/\xEB\x8F\x84\xEA\xB5\xAC") / "sam3.onnx";
  EXPECT_EQ(PathTextConverter::Generic(path), "models/\xEB\x8F\x84\xEA\xB5\xAC/sam3.onnx");
}

#if defined(_WIN32)
TEST(PathTextConverterTest, WritesUtf8RatherThanTheAnsiCodePageOnWindows) {
  EXPECT_EQ(PathTextConverter::Run(std::filesystem::path(L"C:\\\xD14C \xD83C\xDFA5")),
            "C:\\\xED\x85\x8C \xF0\x9F\x8E\xA5");
}
#else
TEST(PathTextConverterTest, KeepsNativeBytesOnPosix) {
  const std::string bytes("raw \xFF\xFE bytes");
  EXPECT_EQ(PathTextConverter::Run(std::filesystem::path(bytes)), bytes);
}
#endif

}  // namespace phase::core::io
