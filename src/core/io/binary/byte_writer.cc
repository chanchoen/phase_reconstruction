#include "core/io/binary/byte_writer.h"

#include <bit>
#include <climits>
#include <cstring>
#include <fstream>
#include <limits>
#include <utility>

#include "wrapped_external/zlib_include.h"

namespace phase::core::io {

void ByteWriter::Reserve(std::size_t byte_count) {
  payload_.reserve(byte_count);
}

void ByteWriter::AppendUint8(std::uint8_t value) {
  payload_.push_back(value);
}

void ByteWriter::AppendUint16(std::uint16_t value) {
  for (int byte = 0; byte < 2; ++byte) {
    payload_.push_back(static_cast<std::uint8_t>((value >> (CHAR_BIT * byte)) & kByteMask_));
  }
}

void ByteWriter::AppendUint32(std::uint32_t value) {
  for (int byte = 0; byte < static_cast<int>(sizeof(std::uint32_t)); ++byte) {
    payload_.push_back(static_cast<std::uint8_t>((value >> (CHAR_BIT * byte)) & kByteMask_));
  }
}

void ByteWriter::AppendInt32(std::int32_t value) {
  AppendUint32(static_cast<std::uint32_t>(value));
}

void ByteWriter::AppendUint64(std::uint64_t value) {
  for (int byte = 0; byte < static_cast<int>(sizeof(std::uint64_t)); ++byte) {
    payload_.push_back(static_cast<std::uint8_t>((value >> (CHAR_BIT * byte)) & kByteMask_));
  }
}

void ByteWriter::AppendInt64(std::int64_t value) {
  AppendUint64(static_cast<std::uint64_t>(value));
}

void ByteWriter::AppendFloat(float value) {
  std::uint32_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  AppendUint32(bits);
}

void ByteWriter::AppendFloats(const float* values, std::size_t count) {
  if constexpr (std::endian::native == std::endian::little) {
    const std::uint8_t* bytes = reinterpret_cast<const std::uint8_t*>(values);
    payload_.insert(payload_.end(), bytes, bytes + count * sizeof(float));
  } else {
    for (std::size_t index = 0; index < count; ++index) {
      AppendFloat(values[index]);
    }
  }
}

void ByteWriter::AppendDouble(double value) {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  AppendUint64(bits);
}

void ByteWriter::AppendString(std::string_view text) {
  AppendUint32(static_cast<std::uint32_t>(text.size()));
  payload_.insert(payload_.end(), text.begin(), text.end());
}

void ByteWriter::AppendBytes(const std::uint8_t* data, std::size_t size) {
  payload_.insert(payload_.end(), data, data + size);
}

std::vector<std::uint8_t> ByteWriter::ReleaseBytes() {
  std::vector<std::uint8_t> bytes = std::move(payload_);
  payload_.clear();
  return bytes;
}

bool ByteWriter::WriteFile(const std::filesystem::path& path, std::string_view magic,
                           std::uint32_t version) const {
  if (magic.size() != kMagicBytes_ ||
      payload_.size() > static_cast<std::size_t>(std::numeric_limits<uLong>::max())) {
    return false;
  }
  uLongf compressed_size = compressBound(static_cast<uLong>(payload_.size()));
  std::vector<std::uint8_t> compressed(static_cast<std::size_t>(compressed_size));
  if (compress2(compressed.data(), &compressed_size, payload_.data(),
                static_cast<uLong>(payload_.size()), Z_BEST_SPEED) != Z_OK) {
    return false;
  }
  return WriteHeaderAndBody(path, magic, version, compressed.data(),
                            static_cast<std::size_t>(compressed_size));
}

bool ByteWriter::WriteUncompressedFile(const std::filesystem::path& path, std::string_view magic,
                                       std::uint32_t version) const {
  if (magic.size() != kMagicBytes_) {
    return false;
  }
  return WriteHeaderAndBody(path, magic, version, payload_.data(), payload_.size());
}

bool ByteWriter::WriteHeaderAndBody(const std::filesystem::path& path, std::string_view magic,
                                    std::uint32_t version, const std::uint8_t* body,
                                    std::size_t body_size) const {
  ByteWriter header;
  header.payload_.assign(magic.begin(), magic.end());
  header.AppendUint32(version);
  header.AppendUint64(payload_.size());
  std::ofstream stream(path, std::ios::binary | std::ios::trunc);
  if (!stream) {
    return false;
  }
  stream.write(reinterpret_cast<const char*>(header.payload_.data()),
               static_cast<std::streamsize>(header.payload_.size()));
  stream.write(reinterpret_cast<const char*>(body), static_cast<std::streamsize>(body_size));
  stream.close();
  return static_cast<bool>(stream);
}

}  // namespace phase::core::io
