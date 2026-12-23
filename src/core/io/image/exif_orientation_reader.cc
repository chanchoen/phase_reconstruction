#include "core/io/image/exif_orientation_reader.h"

#include <algorithm>
#include <climits>
#include <cstring>
#include <fstream>
#include <limits>

#include "wrapped_external/tiny_exif_include.h"

namespace phase::core::io {

bool ExifOrientation::NeedsTransform() const {
  return is_tagged_ && is_supported_ && value_ != 1;
}

int ExifOrientation::value() const {
  return value_;
}

void ExifOrientation::set_value(int value) {
  value_ = value;
}

bool ExifOrientation::is_tagged() const {
  return is_tagged_;
}

void ExifOrientation::set_is_tagged(bool is_tagged) {
  is_tagged_ = is_tagged;
}

bool ExifOrientation::is_supported() const {
  return is_supported_;
}

void ExifOrientation::set_is_supported(bool is_supported) {
  is_supported_ = is_supported;
}

ExifOrientation ExifOrientationReader::Run(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return ExifOrientation();
  }
  std::vector<std::uint8_t> bytes(kMaxHeaderBytes_);
  file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  bytes.resize(static_cast<std::size_t>(std::max<std::streamsize>(file.gcount(), 0)));
  return FromBytes(bytes);
}

ExifOrientation ExifOrientationReader::FromBytes(const std::vector<std::uint8_t>& bytes) {
  const std::size_t size = bytes.size();
  if (size >= kMinJpegBytes_ && bytes[0] == kJpegMarker_ && bytes[1] == kJpegStartOfImage_) {
    return FromJpeg(bytes);
  }
  if (size >= kPngSignature_.size() &&
      std::memcmp(bytes.data(), kPngSignature_.data(), kPngSignature_.size()) == 0) {
    std::size_t at = kPngSignature_.size();
    while (at + kPngChunkOverheadBytes_ <= size) {
      const std::size_t length = ReadBigEndian32(&bytes[at]);
      const std::uint8_t* type = &bytes[at + kPngChunkTypeOffset_];
      if (length > size - at - kPngChunkOverheadBytes_) {
        return ExifOrientation();
      }
      if (std::memcmp(type, "eXIf", kPngChunkTypeBytes_) == 0) {
        return FromTiff(&bytes[at + kPngChunkDataOffset_], length);
      }
      if (std::memcmp(type, "IDAT", kPngChunkTypeBytes_) == 0 ||
          std::memcmp(type, "IEND", kPngChunkTypeBytes_) == 0) {
        return ExifOrientation();
      }
      at += kPngChunkOverheadBytes_ + length;
    }
  }
  return ExifOrientation();
}

ExifOrientation ExifOrientationReader::FromJpeg(const std::vector<std::uint8_t>& bytes) {
  TinyEXIF::EXIFInfo info;
  info.parseFrom(bytes.data(), ClampedLength(bytes.size()));
  return FromTag(info.Orientation);
}

ExifOrientation ExifOrientationReader::FromTiff(const std::uint8_t* tiff, std::size_t size) {
  std::vector<std::uint8_t> segment;
  if (size < kExifHeader_.size() ||
      std::memcmp(tiff, kExifHeader_.data(), kExifHeader_.size()) != 0) {
    segment.assign(kExifHeader_.begin(), kExifHeader_.end());
  }
  segment.insert(segment.end(), tiff, tiff + size);
  TinyEXIF::EXIFInfo info;
  info.clear();
  info.parseFromEXIFSegment(segment.data(), ClampedLength(segment.size()));
  return FromTag(info.Orientation);
}

ExifOrientation ExifOrientationReader::FromTag(std::uint16_t tag) {
  ExifOrientation orientation;
  if (tag == 0) {
    return orientation;
  }
  orientation.set_is_tagged(true);
  orientation.set_value(tag);
  orientation.set_is_supported(tag >= 1 && tag <= kMaxOrientation_);
  return orientation;
}

std::uint32_t ExifOrientationReader::ReadBigEndian32(const std::uint8_t* bytes) {
  return (std::uint32_t{bytes[0]} << (3 * CHAR_BIT)) | (std::uint32_t{bytes[1]} << (2 * CHAR_BIT)) |
         (std::uint32_t{bytes[2]} << CHAR_BIT) | std::uint32_t{bytes[3]};
}

unsigned ExifOrientationReader::ClampedLength(std::size_t size) {
  return static_cast<unsigned>(std::min<std::size_t>(size, std::numeric_limits<unsigned>::max()));
}

}  // namespace phase::core::io
