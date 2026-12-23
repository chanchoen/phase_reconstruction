#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_STREAM_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_STREAM_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <string>

namespace phase::core::io {

class PoseModelBinaryStream {
 public:
  static std::optional<PoseModelBinaryStream> Open(const std::filesystem::path& path);

  template <std::size_t Number>
  std::optional<std::array<std::uint8_t, Number>> ReadBytes();
  template <typename Unsigned>
  std::optional<Unsigned> ReadUnsigned();
  template <std::size_t Number>
  std::optional<std::array<double, Number>> ReadDoubles();
  std::optional<std::int32_t> ReadInt32();
  std::optional<double> ReadDouble();
  std::optional<std::uint64_t> ReadCount(std::uint64_t min_record_bytes);
  std::optional<std::string> ReadNullTerminatedText();
  bool Skip(std::uint64_t count);
  bool IsExhausted() const;

 private:
  static constexpr int kBitsPerByte_ = 8;

  std::ifstream file_;
  std::uint64_t remaining_ = 0;
};

template <std::size_t Number>
std::optional<std::array<std::uint8_t, Number>> PoseModelBinaryStream::ReadBytes() {
  if (Number > remaining_) {
    return std::nullopt;
  }
  std::array<std::uint8_t, Number> bytes;
  file_.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(Number));
  if (!file_) {
    return std::nullopt;
  }
  remaining_ -= Number;
  return bytes;
}

template <typename Unsigned>
std::optional<Unsigned> PoseModelBinaryStream::ReadUnsigned() {
  const std::optional<std::array<std::uint8_t, sizeof(Unsigned)>> bytes =
      ReadBytes<sizeof(Unsigned)>();
  if (!bytes) {
    return std::nullopt;
  }
  Unsigned assembled = 0;
  for (std::size_t index = 0; index < bytes->size(); ++index) {
    assembled = static_cast<Unsigned>(
        assembled | (static_cast<Unsigned>((*bytes)[index]) << (kBitsPerByte_ * index)));
  }
  return assembled;
}

template <std::size_t Number>
std::optional<std::array<double, Number>> PoseModelBinaryStream::ReadDoubles() {
  std::array<double, Number> values;
  for (auto& value : values) {
    const std::optional<double> read = ReadDouble();
    if (!read) {
      return std::nullopt;
    }
    value = *read;
  }
  return values;
}

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_STREAM_H_
