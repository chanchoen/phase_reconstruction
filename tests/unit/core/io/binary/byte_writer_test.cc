#include "core/io/binary/byte_writer.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "core/io/binary/byte_reader.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

static std::vector<std::uint8_t> FileBytes(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(stream),
                                   std::istreambuf_iterator<char>());
}

static std::vector<std::uint8_t> PayloadBytes(const std::filesystem::path& path, std::size_t size) {
  std::optional<ByteReader> reader = ByteReader::ReadFile(path, "PTTEST__", 3);
  std::vector<std::uint8_t> bytes(size);
  if (!reader.has_value() || reader->remaining() != size ||
      !reader->ReadBytes(size, bytes.data())) {
    return {};
  }
  return bytes;
}

TEST(ByteWriter, WritesMagicVersionAndPayloadSizeBeforeTheCompressedPayload) {
  const test_support::ScopedTempDirectory directory;
  ByteWriter writer;
  for (int index = 0; index < 1000; ++index) {
    writer.AppendUint32(7);
  }
  const std::filesystem::path path = directory.path() / "blob.bin";
  ASSERT_TRUE(writer.WriteFile(path, "PTTEST__", 3));
  const std::vector<std::uint8_t> bytes = FileBytes(path);
  ASSERT_GT(bytes.size(), 20u);
  EXPECT_EQ(std::string(bytes.begin(), bytes.begin() + 8), "PTTEST__");
  EXPECT_EQ(std::vector<std::uint8_t>(bytes.begin() + 8, bytes.begin() + 12),
            (std::vector<std::uint8_t>{3, 0, 0, 0}));
  EXPECT_EQ(std::vector<std::uint8_t>(bytes.begin() + 12, bytes.begin() + 20),
            (std::vector<std::uint8_t>{0xa0, 0x0f, 0, 0, 0, 0, 0, 0}));
  EXPECT_LT(bytes.size(), 4000u) << "the payload is compressed";
}

TEST(ByteWriter, AppendsLittleEndianValuesAndLengthPrefixedStrings) {
  const test_support::ScopedTempDirectory directory;
  ByteWriter writer;
  writer.AppendUint8(0xab);
  writer.AppendUint32(0x04030201u);
  writer.AppendInt32(-2);
  writer.AppendUint64(0x0807060504030201ull);
  writer.AppendFloat(1.0f);
  writer.AppendString("hi");
  const std::uint8_t raw[] = {9, 8};
  writer.AppendBytes(raw, 2);
  const std::filesystem::path path = directory.path() / "values.bin";
  ASSERT_TRUE(writer.WriteFile(path, "PTTEST__", 3));
  const std::vector<std::uint8_t> expected = {0xab, 1, 2, 3, 4, 0xfe, 0xff, 0xff, 0xff, 1,
                                              2,    3, 4, 5, 6, 7,    8,    0,    0,    0x80,
                                              0x3f, 2, 0, 0, 0, 'h',  'i',  9,    8};
  EXPECT_EQ(PayloadBytes(path, expected.size()), expected);
}

TEST(ByteWriter, AnEmptyPayloadStillWritesAReadableFile) {
  const test_support::ScopedTempDirectory directory;
  const ByteWriter writer;
  const std::filesystem::path path = directory.path() / "empty.bin";
  ASSERT_TRUE(writer.WriteFile(path, "PTTEST__", 3));
  std::optional<ByteReader> reader = ByteReader::ReadFile(path, "PTTEST__", 3);
  ASSERT_TRUE(reader.has_value());
  EXPECT_TRUE(reader->IsAtEnd());
}

TEST(ByteWriter, RefusesAMagicThatIsNotEightBytesAndAnUnwritablePath) {
  const test_support::ScopedTempDirectory directory;
  ByteWriter writer;
  writer.AppendUint8(1);
  EXPECT_FALSE(writer.WriteFile(directory.path() / "short.bin", "SHORT", 1));
  EXPECT_FALSE(std::filesystem::exists(directory.path() / "short.bin"));
  EXPECT_FALSE(writer.WriteFile(directory.path() / "longer.bin", "MAGICTOOLONG", 1));
  EXPECT_FALSE(writer.WriteFile(directory.path() / "missing" / "blob.bin", "PTTEST__", 1));
}

TEST(ByteWriter, ReleasesTheLittleEndianBytesAndStartsOver) {
  ByteWriter writer;
  writer.Reserve(16);
  writer.AppendUint16(0x0201u);
  writer.AppendFloat(1.0f);
  writer.AppendInt32(-2);
  EXPECT_EQ(writer.ReleaseBytes(),
            (std::vector<std::uint8_t>{1, 2, 0, 0, 0x80, 0x3f, 0xfe, 0xff, 0xff, 0xff}));
  EXPECT_TRUE(writer.ReleaseBytes().empty());
  writer.AppendUint8(7);
  EXPECT_EQ(writer.ReleaseBytes(), (std::vector<std::uint8_t>{7}));
}

TEST(ByteWriter, WritesTheHeaderAndThePayloadAsItIsWithoutCompression) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "raw.bin";
  ByteWriter writer;
  const float values[] = {1.0f, -2.0f};
  writer.AppendFloats(values, 2);
  ASSERT_TRUE(writer.WriteUncompressedFile(path, "PTTEST__", 4));
  EXPECT_EQ(FileBytes(path), (std::vector<std::uint8_t>{
                                 'P', 'T', 'T', 'E', 'S', 'T', '_', '_',  4,    0, 0, 0, 8,   0, 0,
                                 0,   0,   0,   0,   0,   0,   0,   0x80, 0x3f, 0, 0, 0, 0xc0}));
  EXPECT_FALSE(writer.WriteUncompressedFile(path, "PTTEST", 4));
}

TEST(ByteWriter, AppendsManyFloatsAsTheSameLittleEndianBytesAsOneAtATime) {
  const float values[] = {0.5f, -0.375f, 3.0f};
  ByteWriter many;
  many.AppendFloats(values, 3);
  ByteWriter single;
  for (const float value : values) {
    single.AppendFloat(value);
  }
  EXPECT_EQ(many.ReleaseBytes(), single.ReleaseBytes());
}

}  // namespace phase::core::io
