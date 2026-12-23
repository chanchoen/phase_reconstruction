#include "core/io/pose_model/pose_model_binary_stream.h"

#include <bit>
#include <system_error>

namespace phase::core::io {

std::optional<PoseModelBinaryStream> PoseModelBinaryStream::Open(
    const std::filesystem::path& path) {
  std::error_code error;
  const std::uintmax_t file_size = std::filesystem::file_size(path, error);
  if (error) {
    return std::nullopt;
  }
  PoseModelBinaryStream stream;
  stream.file_.open(path, std::ios::binary);
  stream.remaining_ = static_cast<std::uint64_t>(file_size);
  if (!stream.file_) {
    return std::nullopt;
  }
  return stream;
}

std::optional<std::int32_t> PoseModelBinaryStream::ReadInt32() {
  const std::optional<std::uint32_t> raw = ReadUnsigned<std::uint32_t>();
  if (!raw) {
    return std::nullopt;
  }
  return std::bit_cast<std::int32_t>(*raw);
}

std::optional<double> PoseModelBinaryStream::ReadDouble() {
  const std::optional<std::uint64_t> raw = ReadUnsigned<std::uint64_t>();
  if (!raw) {
    return std::nullopt;
  }
  return std::bit_cast<double>(*raw);
}

std::optional<std::uint64_t> PoseModelBinaryStream::ReadCount(std::uint64_t min_record_bytes) {
  const std::optional<std::uint64_t> count = ReadUnsigned<std::uint64_t>();
  if (!count || *count > remaining_ / min_record_bytes) {
    return std::nullopt;
  }
  return count;
}

std::optional<std::string> PoseModelBinaryStream::ReadNullTerminatedText() {
  std::string text;
  for (;;) {
    const std::optional<std::array<std::uint8_t, 1>> character = ReadBytes<1>();
    if (!character) {
      return std::nullopt;
    }
    if ((*character)[0] == '\0') {
      return text;
    }
    text.push_back(static_cast<char>((*character)[0]));
  }
}

bool PoseModelBinaryStream::Skip(std::uint64_t count) {
  if (count > remaining_) {
    return false;
  }
  file_.seekg(static_cast<std::streamoff>(count), std::ios::cur);
  if (!file_) {
    return false;
  }
  remaining_ -= count;
  return true;
}

bool PoseModelBinaryStream::IsExhausted() const {
  return remaining_ == 0;
}

}  // namespace phase::core::io
