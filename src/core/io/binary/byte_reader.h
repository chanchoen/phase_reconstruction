#ifndef CORE_IO_BINARY_BYTE_READER_H_
#define CORE_IO_BINARY_BYTE_READER_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/io/binary/byte_writer.h"

namespace phase::core::io {

class ByteReader {
 public:
  ByteReader() = default;
  explicit ByteReader(std::vector<std::uint8_t> payload);

  static std::optional<ByteReader> ReadFile(const std::filesystem::path& path,
                                            std::string_view magic, std::uint32_t version);
  static std::optional<ByteReader> ReadUncompressedFile(const std::filesystem::path& path,
                                                        std::string_view magic,
                                                        std::uint32_t version);

  std::optional<std::uint8_t> ReadUint8();
  std::optional<std::uint16_t> ReadUint16();
  std::optional<std::uint32_t> ReadUint32();
  std::optional<std::int32_t> ReadInt32();
  std::optional<std::uint64_t> ReadUint64();
  std::optional<std::int64_t> ReadInt64();
  std::optional<float> ReadFloat();
  bool ReadFloats(std::size_t count, float* values);
  std::optional<double> ReadDouble();
  std::optional<std::string> ReadString();
  bool ReadBytes(std::size_t size, std::uint8_t* data);
  bool IsAtEnd() const;
  std::size_t remaining() const;

  static constexpr std::uint64_t kMaxPayloadBytes_ = std::uint64_t{1} << 36;

 private:
  static std::optional<std::uint64_t> ReadPayloadSize(const std::vector<std::uint8_t>& bytes,
                                                      std::string_view magic,
                                                      std::uint32_t version);

  static constexpr std::size_t kHeaderBytes_ = ByteWriter::kMagicBytes_ + 4 + 8;

  std::vector<std::uint8_t> payload_;
  std::size_t offset_ = 0;
};

}  // namespace phase::core::io

#endif  // CORE_IO_BINARY_BYTE_READER_H_
