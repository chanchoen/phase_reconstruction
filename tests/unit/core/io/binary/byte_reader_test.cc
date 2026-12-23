#include "core/io/binary/byte_reader.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "core/io/binary/byte_writer.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

static std::filesystem::path WriteSample(const std::filesystem::path& directory) {
  ByteWriter writer;
  writer.AppendUint8(200);
  writer.AppendUint32(4000000000u);
  writer.AppendInt32(-123456);
  writer.AppendUint64(0x1122334455667788ull);
  writer.AppendInt64(-9876543210ll);
  writer.AppendFloat(-0.375f);
  writer.AppendDouble(1.0 / 3.0);
  writer.AppendString("phase");
  writer.AppendString("");
  const std::uint8_t raw[] = {7, 6, 5};
  writer.AppendBytes(raw, 3);
  const std::filesystem::path path = directory / "sample.bin";
  EXPECT_TRUE(writer.WriteFile(path, "PTSAMPLE", 2));
  return path;
}

static void WriteRaw(const std::filesystem::path& path, const std::vector<std::uint8_t>& bytes) {
  std::ofstream stream(path, std::ios::binary | std::ios::trunc);
  stream.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
}

static std::vector<std::uint8_t> ReadRaw(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(stream),
                                   std::istreambuf_iterator<char>());
}

TEST(ByteReader, ReadsBackEveryValueTheWriterAppended) {
  const test_support::ScopedTempDirectory directory;
  std::optional<ByteReader> reader =
      ByteReader::ReadFile(WriteSample(directory.path()), "PTSAMPLE", 2);
  ASSERT_TRUE(reader.has_value());
  EXPECT_EQ(reader->remaining(), 1u + 4 + 4 + 8 + 8 + 4 + 8 + 4 + 5 + 4 + 3);
  EXPECT_EQ(reader->ReadUint8(), std::optional<std::uint8_t>(200));
  EXPECT_EQ(reader->ReadUint32(), std::optional<std::uint32_t>(4000000000u));
  EXPECT_EQ(reader->ReadInt32(), std::optional<std::int32_t>(-123456));
  EXPECT_EQ(reader->ReadUint64(), std::optional<std::uint64_t>(0x1122334455667788ull));
  EXPECT_EQ(reader->ReadInt64(), std::optional<std::int64_t>(-9876543210ll));
  EXPECT_EQ(reader->ReadFloat(), std::optional<float>(-0.375f));
  EXPECT_EQ(reader->ReadDouble(), std::optional<double>(1.0 / 3.0));
  EXPECT_EQ(reader->ReadString(), std::optional<std::string>("phase"));
  EXPECT_EQ(reader->ReadString(), std::optional<std::string>(""));
  std::uint8_t raw[3] = {};
  ASSERT_TRUE(reader->ReadBytes(3, raw));
  EXPECT_EQ(std::vector<std::uint8_t>(raw, raw + 3), (std::vector<std::uint8_t>{7, 6, 5}));
  EXPECT_TRUE(reader->IsAtEnd());
  EXPECT_EQ(reader->remaining(), 0u);
}

TEST(ByteReader, ReadingPastTheEndYieldsNothingAndKeepsThePosition) {
  const test_support::ScopedTempDirectory directory;
  ByteWriter writer;
  writer.AppendUint8(1);
  writer.AppendUint32(100);
  const std::filesystem::path path = directory.path() / "short.bin";
  ASSERT_TRUE(writer.WriteFile(path, "PTSAMPLE", 1));
  std::optional<ByteReader> reader = ByteReader::ReadFile(path, "PTSAMPLE", 1);
  ASSERT_TRUE(reader.has_value());
  EXPECT_FALSE(reader->ReadUint64().has_value());
  EXPECT_FALSE(reader->ReadDouble().has_value());
  EXPECT_EQ(reader->remaining(), 5u);
  ASSERT_TRUE(reader->ReadUint8().has_value());
  EXPECT_FALSE(reader->ReadString().has_value()) << "a length of 100 over an empty rest";
  EXPECT_TRUE(reader->IsAtEnd());
  EXPECT_FALSE(reader->ReadUint8().has_value());
  EXPECT_FALSE(reader->ReadUint32().has_value());
  EXPECT_FALSE(reader->ReadInt32().has_value());
  EXPECT_FALSE(reader->ReadInt64().has_value());
  EXPECT_FALSE(reader->ReadFloat().has_value());
  std::uint8_t byte = 0;
  EXPECT_FALSE(reader->ReadBytes(1, &byte));
  EXPECT_TRUE(reader->ReadBytes(0, nullptr));
}

TEST(ByteReader, RejectsAnotherMagicOrVersion) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = WriteSample(directory.path());
  EXPECT_TRUE(ByteReader::ReadFile(path, "PTSAMPLE", 2).has_value());
  EXPECT_FALSE(ByteReader::ReadFile(path, "PTOTHER_", 2).has_value());
  EXPECT_FALSE(ByteReader::ReadFile(path, "PTSAMPLE", 3).has_value());
  EXPECT_FALSE(ByteReader::ReadFile(path, "PTSAMP", 2).has_value());
}

TEST(ByteReader, RejectsMissingTruncatedAndCorruptFiles) {
  const test_support::ScopedTempDirectory directory;
  EXPECT_FALSE(ByteReader::ReadFile(directory.path() / "missing.bin", "PTSAMPLE", 2).has_value());
  const std::filesystem::path path = WriteSample(directory.path());
  const std::vector<std::uint8_t> bytes = ReadRaw(path);
  ASSERT_GT(bytes.size(), 24u);

  const std::filesystem::path header_only = directory.path() / "header_only.bin";
  WriteRaw(header_only, std::vector<std::uint8_t>(bytes.begin(), bytes.begin() + 10));
  EXPECT_FALSE(ByteReader::ReadFile(header_only, "PTSAMPLE", 2).has_value());

  const std::filesystem::path truncated = directory.path() / "truncated.bin";
  WriteRaw(truncated, std::vector<std::uint8_t>(bytes.begin(), bytes.end() - 4));
  EXPECT_FALSE(ByteReader::ReadFile(truncated, "PTSAMPLE", 2).has_value());

  std::vector<std::uint8_t> wrong_size = bytes;
  wrong_size[12] = static_cast<std::uint8_t>(wrong_size[12] + 1);
  const std::filesystem::path resized = directory.path() / "resized.bin";
  WriteRaw(resized, wrong_size);
  EXPECT_FALSE(ByteReader::ReadFile(resized, "PTSAMPLE", 2).has_value());

  std::vector<std::uint8_t> huge = bytes;
  for (int byte = 12; byte < 20; ++byte) {
    huge[static_cast<std::size_t>(byte)] = 0xff;
  }
  const std::filesystem::path oversized = directory.path() / "oversized.bin";
  WriteRaw(oversized, huge);
  EXPECT_FALSE(ByteReader::ReadFile(oversized, "PTSAMPLE", 2).has_value());
}

TEST(ByteReader, ReadsLittleEndianValuesFromBytesInMemory) {
  ByteReader reader(std::vector<std::uint8_t>{1, 2, 0, 0, 0x80, 0x3f, 0xfe, 0xff, 0xff, 0xff, 9});
  EXPECT_EQ(reader.ReadUint16(), std::optional<std::uint16_t>(0x0201u));
  EXPECT_EQ(reader.ReadFloat(), std::optional<float>(1.0f));
  EXPECT_EQ(reader.ReadInt32(), std::optional<std::int32_t>(-2));
  EXPECT_FALSE(reader.ReadUint16().has_value());
  EXPECT_EQ(reader.remaining(), 1u);
  EXPECT_EQ(reader.ReadUint8(), std::optional<std::uint8_t>(9));
  EXPECT_TRUE(reader.IsAtEnd());
}

TEST(ByteReader, ReadsBackAnUncompressedFileAndItsFloats) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "raw.bin";
  ByteWriter writer;
  const float values[] = {1.5f, -4.0f, 0.25f};
  writer.AppendFloats(values, 3);
  ASSERT_TRUE(writer.WriteUncompressedFile(path, "PTSAMPLE", 7));
  std::optional<ByteReader> reader = ByteReader::ReadUncompressedFile(path, "PTSAMPLE", 7);
  ASSERT_TRUE(reader.has_value());
  float read[3] = {};
  ASSERT_TRUE(reader->ReadFloats(3, read));
  EXPECT_EQ(read[0], 1.5f);
  EXPECT_EQ(read[1], -4.0f);
  EXPECT_EQ(read[2], 0.25f);
  EXPECT_TRUE(reader->IsAtEnd());
  EXPECT_FALSE(reader->ReadFloats(1, read));
}

TEST(ByteReader, RejectsAnUncompressedFileOfAnotherVersionOrSize) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "raw.bin";
  ByteWriter writer;
  writer.AppendUint32(9);
  ASSERT_TRUE(writer.WriteUncompressedFile(path, "PTSAMPLE", 7));
  EXPECT_FALSE(ByteReader::ReadUncompressedFile(path, "PTSAMPLE", 8).has_value());
  EXPECT_FALSE(ByteReader::ReadUncompressedFile(path, "PTOTHER_", 7).has_value());
  EXPECT_FALSE(ByteReader::ReadFile(path, "PTSAMPLE", 7).has_value());
  std::vector<std::uint8_t> bytes = ReadRaw(path);
  bytes.pop_back();
  const std::filesystem::path cut = directory.path() / "cut.bin";
  WriteRaw(cut, bytes);
  EXPECT_FALSE(ByteReader::ReadUncompressedFile(cut, "PTSAMPLE", 7).has_value());
  EXPECT_FALSE(ByteReader::ReadUncompressedFile(directory.path() / "missing.bin", "PTSAMPLE", 7)
                   .has_value());
}

}  // namespace phase::core::io
