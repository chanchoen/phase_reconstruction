#ifndef CORE_IO_IMAGE_EXIF_ORIENTATION_READER_H_
#define CORE_IO_IMAGE_EXIF_ORIENTATION_READER_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace phase::core::io {

class ExifOrientation {
 public:
  bool NeedsTransform() const;

  int value() const;
  void set_value(int value);
  bool is_tagged() const;
  void set_is_tagged(bool is_tagged);
  bool is_supported() const;
  void set_is_supported(bool is_supported);

 private:
  int value_ = 1;
  bool is_tagged_ = false;
  bool is_supported_ = true;
};

class ExifOrientationReader {
 public:
  static ExifOrientation Run(const std::filesystem::path& path);
  static ExifOrientation FromBytes(const std::vector<std::uint8_t>& bytes);

  static constexpr std::size_t kMaxHeaderBytes_ = std::size_t{1} << 20;

 private:
  static constexpr int kMaxOrientation_ = 8;
  static constexpr std::size_t kPngChunkOverheadBytes_ = 12;
  static constexpr std::size_t kPngChunkDataOffset_ = 8;
  static constexpr std::size_t kPngChunkTypeBytes_ = 4;
  static constexpr std::size_t kPngChunkTypeOffset_ = 4;
  static constexpr std::uint8_t kJpegStartOfImage_ = 0xD8;
  static constexpr std::uint8_t kJpegMarker_ = 0xFF;
  static constexpr std::size_t kMinJpegBytes_ = 4;
  static ExifOrientation FromJpeg(const std::vector<std::uint8_t>& bytes);
  static ExifOrientation FromTiff(const std::uint8_t* tiff, std::size_t size);
  static ExifOrientation FromTag(std::uint16_t tag);
  static std::uint32_t ReadBigEndian32(const std::uint8_t* bytes);
  static unsigned ClampedLength(std::size_t size);

  static constexpr std::array<std::uint8_t, 8> kPngSignature_ = {0x89, 'P',  'N',  'G',
                                                                 '\r', '\n', 0x1A, '\n'};
  static constexpr std::array<std::uint8_t, 6> kExifHeader_ = {'E', 'x', 'i', 'f', 0, 0};
};

}  // namespace phase::core::io

#endif  // CORE_IO_IMAGE_EXIF_ORIENTATION_READER_H_
