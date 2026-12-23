#include "core/io/pose_model/pose_model_binary_stream.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "pose_model_test_support.h"

namespace phase::core::io {

using test_support::ByteWriter;
using test_support::ScopedTempDirectory;

TEST(PoseModelBinaryStreamTest, MissingFileCannotBeOpened) {
  ScopedTempDirectory directory;
  EXPECT_FALSE(PoseModelBinaryStream::Open(directory.path() / "missing.bin").has_value());
}

TEST(PoseModelBinaryStreamTest, ReadsLittleEndianValuesUntilExhausted) {
  ScopedTempDirectory directory;
  ByteWriter writer;
  writer.Uint32(0x01020304u);
  writer.Int32(-7);
  writer.Double(2.5);
  writer.NullTerminated("frame.png");
  writer.Uint8(9);
  test_support::WriteFile(directory.path() / "values.bin", writer.bytes());

  std::optional<PoseModelBinaryStream> stream =
      PoseModelBinaryStream::Open(directory.path() / "values.bin");
  ASSERT_TRUE(stream.has_value());
  EXPECT_EQ(stream->ReadUnsigned<std::uint32_t>(), 0x01020304u);
  EXPECT_EQ(stream->ReadInt32(), -7);
  EXPECT_EQ(stream->ReadDouble(), 2.5);
  EXPECT_EQ(stream->ReadNullTerminatedText(), std::string("frame.png"));
  EXPECT_FALSE(stream->IsExhausted());
  const std::optional<std::array<std::uint8_t, 1>> last = stream->ReadBytes<1>();
  ASSERT_TRUE(last.has_value());
  EXPECT_EQ((*last)[0], 9);
  EXPECT_TRUE(stream->IsExhausted());
  EXPECT_FALSE(stream->ReadBytes<1>().has_value());
}

TEST(PoseModelBinaryStreamTest, CountsLargerThanTheRemainingRecordsAreRejected) {
  ScopedTempDirectory directory;
  ByteWriter writer;
  writer.Uint64(2);
  writer.Uint64(0);
  test_support::WriteFile(directory.path() / "count.bin", writer.bytes());

  std::optional<PoseModelBinaryStream> stream =
      PoseModelBinaryStream::Open(directory.path() / "count.bin");
  ASSERT_TRUE(stream.has_value());
  EXPECT_FALSE(stream->ReadCount(8).has_value());
}

TEST(PoseModelBinaryStreamTest, SkipStopsAtTheEndOfTheFile) {
  ScopedTempDirectory directory;
  ByteWriter writer;
  writer.Uint64(0);
  test_support::WriteFile(directory.path() / "skip.bin", writer.bytes());

  std::optional<PoseModelBinaryStream> stream =
      PoseModelBinaryStream::Open(directory.path() / "skip.bin");
  ASSERT_TRUE(stream.has_value());
  EXPECT_FALSE(stream->Skip(9));
  EXPECT_TRUE(stream->Skip(8));
  EXPECT_TRUE(stream->IsExhausted());
}

TEST(PoseModelBinaryStreamTest, UnterminatedTextIsRejected) {
  ScopedTempDirectory directory;
  test_support::WriteFile(directory.path() / "text.bin", "abc");

  std::optional<PoseModelBinaryStream> stream =
      PoseModelBinaryStream::Open(directory.path() / "text.bin");
  ASSERT_TRUE(stream.has_value());
  EXPECT_FALSE(stream->ReadNullTerminatedText().has_value());
}

}  // namespace phase::core::io
