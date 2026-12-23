#ifndef CORE_IO_BINARY_BYTE_WRITER_H_
#define CORE_IO_BINARY_BYTE_WRITER_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace phase::core::io {

class ByteWriter {
 public:
  void Reserve(std::size_t byte_count);
  void AppendUint8(std::uint8_t value);
  void AppendUint16(std::uint16_t value);
  void AppendUint32(std::uint32_t value);
  void AppendInt32(std::int32_t value);
  void AppendUint64(std::uint64_t value);
  void AppendInt64(std::int64_t value);
  void AppendFloat(float value);
  void AppendFloats(const float* values, std::size_t count);
  void AppendDouble(double value);
  void AppendString(std::string_view text);
  void AppendBytes(const std::uint8_t* data, std::size_t size);

  std::vector<std::uint8_t> ReleaseBytes();
  bool WriteFile(const std::filesystem::path& path, std::string_view magic,
                 std::uint32_t version) const;
  bool WriteUncompressedFile(const std::filesystem::path& path, std::string_view magic,
                             std::uint32_t version) const;

  static constexpr std::size_t kMagicBytes_ = 8;

 private:
  bool WriteHeaderAndBody(const std::filesystem::path& path, std::string_view magic,
                          std::uint32_t version, const std::uint8_t* body,
                          std::size_t body_size) const;

  static constexpr std::uint32_t kByteMask_ = 0xffu;
  std::vector<std::uint8_t> payload_;
};

}  // namespace phase::core::io

#endif  // CORE_IO_BINARY_BYTE_WRITER_H_
