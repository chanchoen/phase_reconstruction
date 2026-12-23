#include "core/io/binary/byte_reader.h"

#include <bit>
#include <climits>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <system_error>
#include <utility>

#include "wrapped_external/zlib_include.h"

namespace phase::core::io {

ByteReader::ByteReader(std::vector<std::uint8_t> payload) : payload_(std::move(payload)) {}

std::optional<ByteReader> ByteReader::ReadFile(const std::filesystem::path& path,
                                               std::string_view magic, std::uint32_t version) {
  std::error_code error;
  const std::uintmax_t file_size = std::filesystem::file_size(path, error);
  if (error || file_size < kHeaderBytes_ ||
      file_size > static_cast<std::uintmax_t>(std::numeric_limits<uLong>::max())) {
    return std::nullopt;
  }
  std::ifstream stream(path, std::ios::binary);
  std::vector<std::uint8_t> bytes(static_cast<std::size_t>(file_size));
  stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  if (!stream) {
    return std::nullopt;
  }
  const std::optional<std::uint64_t> stored_payload_size = ReadPayloadSize(bytes, magic, version);
  if (!stored_payload_size.has_value() ||
      *stored_payload_size > static_cast<std::uint64_t>(std::numeric_limits<uLong>::max())) {
    return std::nullopt;
  }
  const std::uint64_t payload_size = *stored_payload_size;
  ByteReader reader;
  reader.payload_.resize(static_cast<std::size_t>(payload_size));
  uLongf inflated_size = static_cast<uLongf>(payload_size);
  if (uncompress(reader.payload_.data(), &inflated_size, bytes.data() + kHeaderBytes_,
                 static_cast<uLong>(bytes.size() - kHeaderBytes_)) != Z_OK ||
      inflated_size != payload_size) {
    return std::nullopt;
  }
  return reader;
}

std::optional<ByteReader> ByteReader::ReadUncompressedFile(const std::filesystem::path& path,
                                                           std::string_view magic,
                                                           std::uint32_t version) {
  std::error_code error;
  const std::uintmax_t file_size = std::filesystem::file_size(path, error);
  if (error || file_size < kHeaderBytes_) {
    return std::nullopt;
  }
  std::ifstream stream(path, std::ios::binary);
  std::vector<std::uint8_t> header(kHeaderBytes_);
  stream.read(reinterpret_cast<char*>(header.data()), static_cast<std::streamsize>(header.size()));
  if (!stream) {
    return std::nullopt;
  }
  const std::optional<std::uint64_t> payload_size = ReadPayloadSize(header, magic, version);
  if (!payload_size.has_value() || file_size - kHeaderBytes_ != *payload_size) {
    return std::nullopt;
  }
  ByteReader reader;
  reader.payload_.resize(static_cast<std::size_t>(*payload_size));
  stream.read(reinterpret_cast<char*>(reader.payload_.data()),
              static_cast<std::streamsize>(reader.payload_.size()));
  if (!stream) {
    return std::nullopt;
  }
  return reader;
}

std::optional<std::uint64_t> ByteReader::ReadPayloadSize(const std::vector<std::uint8_t>& bytes,
                                                         std::string_view magic,
                                                         std::uint32_t version) {
  if (bytes.size() < kHeaderBytes_ || magic.size() != ByteWriter::kMagicBytes_ ||
      std::memcmp(bytes.data(), magic.data(), ByteWriter::kMagicBytes_) != 0) {
    return std::nullopt;
  }
  ByteReader header;
  header.payload_.assign(bytes.begin() + ByteWriter::kMagicBytes_, bytes.begin() + kHeaderBytes_);
  const std::optional<std::uint32_t> stored_version = header.ReadUint32();
  const std::optional<std::uint64_t> stored_payload_size = header.ReadUint64();
  if (!stored_version.has_value() || !stored_payload_size.has_value() ||
      *stored_version != version || *stored_payload_size > kMaxPayloadBytes_) {
    return std::nullopt;
  }
  return stored_payload_size;
}

std::optional<std::uint8_t> ByteReader::ReadUint8() {
  if (remaining() < 1) {
    return std::nullopt;
  }
  return payload_[offset_++];
}

std::optional<std::uint16_t> ByteReader::ReadUint16() {
  if (remaining() < 2) {
    return std::nullopt;
  }
  std::uint16_t result = 0;
  for (int byte = 0; byte < 2; ++byte) {
    result = static_cast<std::uint16_t>(
        result | static_cast<std::uint16_t>(payload_[offset_ + byte]) << (CHAR_BIT * byte));
  }
  offset_ += 2;
  return result;
}

std::optional<std::uint32_t> ByteReader::ReadUint32() {
  if (remaining() < sizeof(std::uint32_t)) {
    return std::nullopt;
  }
  std::uint32_t result = 0;
  for (int byte = 0; byte < static_cast<int>(sizeof(std::uint32_t)); ++byte) {
    result |= static_cast<std::uint32_t>(payload_[offset_ + byte]) << (CHAR_BIT * byte);
  }
  offset_ += sizeof(std::uint32_t);
  return result;
}

std::optional<std::int32_t> ByteReader::ReadInt32() {
  const std::optional<std::uint32_t> bits = ReadUint32();
  if (!bits.has_value()) {
    return std::nullopt;
  }
  return static_cast<std::int32_t>(*bits);
}

std::optional<std::uint64_t> ByteReader::ReadUint64() {
  if (remaining() < sizeof(std::uint64_t)) {
    return std::nullopt;
  }
  std::uint64_t result = 0;
  for (int byte = 0; byte < static_cast<int>(sizeof(std::uint64_t)); ++byte) {
    result |= static_cast<std::uint64_t>(payload_[offset_ + byte]) << (CHAR_BIT * byte);
  }
  offset_ += sizeof(std::uint64_t);
  return result;
}

std::optional<std::int64_t> ByteReader::ReadInt64() {
  const std::optional<std::uint64_t> bits = ReadUint64();
  if (!bits.has_value()) {
    return std::nullopt;
  }
  return static_cast<std::int64_t>(*bits);
}

std::optional<float> ByteReader::ReadFloat() {
  const std::optional<std::uint32_t> bits = ReadUint32();
  if (!bits.has_value()) {
    return std::nullopt;
  }
  float value = 0.0f;
  std::memcpy(&value, &*bits, sizeof(value));
  return value;
}

bool ByteReader::ReadFloats(std::size_t count, float* values) {
  if (remaining() / sizeof(float) < count) {
    return false;
  }
  if constexpr (std::endian::native == std::endian::little) {
    if (count > 0) {
      std::memcpy(values, payload_.data() + offset_, count * sizeof(float));
    }
    offset_ += count * sizeof(float);
  } else {
    for (std::size_t index = 0; index < count; ++index) {
      values[index] = *ReadFloat();
    }
  }
  return true;
}

std::optional<double> ByteReader::ReadDouble() {
  const std::optional<std::uint64_t> bits = ReadUint64();
  if (!bits.has_value()) {
    return std::nullopt;
  }
  double value = 0.0;
  std::memcpy(&value, &*bits, sizeof(value));
  return value;
}

std::optional<std::string> ByteReader::ReadString() {
  const std::optional<std::uint32_t> size = ReadUint32();
  if (!size.has_value() || remaining() < *size) {
    return std::nullopt;
  }
  std::string text(reinterpret_cast<const char*>(payload_.data() + offset_), *size);
  offset_ += *size;
  return text;
}

bool ByteReader::ReadBytes(std::size_t size, std::uint8_t* data) {
  if (remaining() < size) {
    return false;
  }
  if (size > 0) {
    std::memcpy(data, payload_.data() + offset_, size);
  }
  offset_ += size;
  return true;
}

bool ByteReader::IsAtEnd() const {
  return offset_ == payload_.size();
}

std::size_t ByteReader::remaining() const {
  return payload_.size() - offset_;
}

}  // namespace phase::core::io
