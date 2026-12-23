#ifndef TEST_UNIT_INFRASTRUCTURE_VIDEO_VIDEO_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_VIDEO_VIDEO_TEST_SUPPORT_H_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/io/image/image_writer.h"
#include "core/ports/input/video_frame_stream.h"
#include "domain/frame/rgb_image.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::infrastructure::video::test_support {

using ::phase::test_support::ScopedTempDirectory;

inline std::vector<domain::frame::SourceFrame> ReadFrames(core::ports::VideoFrameStream& stream) {
  std::vector<domain::frame::SourceFrame> frames;
  while (std::optional<domain::frame::SourceFrame> frame = stream.Next({})) {
    frames.push_back(std::move(*frame));
  }
  return frames;
}

inline std::string UnicodeTempDirectoryLabel() {
  return "phase video 100% \xED\x85\x8C";
}

inline domain::frame::RgbImage MakePatternFrame(int width, int height, int square, int shift,
                                                bool inverted) {
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  std::vector<std::uint8_t>& pixels = image.pixels();
  pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
  for (int row = 0; row < height; ++row) {
    for (int column = 0; column < width; ++column) {
      const bool bright = (((column + shift) / square + row / square) % 2 == 0) != inverted;
      const std::uint8_t value = bright ? 235 : 16;
      const std::size_t offset = (static_cast<std::size_t>(row) * static_cast<std::size_t>(width) +
                                  static_cast<std::size_t>(column)) *
                                 3;
      pixels[offset] = value;
      pixels[offset + 1] = value;
      pixels[offset + 2] = value;
    }
  }
  return image;
}

inline void AppendTestVideoUint32(std::string* bytes, std::uint32_t value) {
  for (int shift = 0; shift < 32; shift += 8) {
    bytes->push_back(static_cast<char>((value >> shift) & 0xFFu));
  }
}

inline void AppendTestVideoUint16(std::string* bytes, std::uint16_t value) {
  bytes->push_back(static_cast<char>(value & 0xFFu));
  bytes->push_back(static_cast<char>((value >> 8) & 0xFFu));
}

inline std::string MakeTestVideoChunk(const std::string& id, const std::string& data) {
  std::string chunk = id;
  AppendTestVideoUint32(&chunk, static_cast<std::uint32_t>(data.size()));
  chunk += data;
  if (data.size() % 2 == 1) {
    chunk.push_back('\0');
  }
  return chunk;
}

inline std::string MakeTestVideoList(const std::string& type, const std::string& data) {
  return MakeTestVideoChunk("LIST", type + data);
}

inline std::string ReadTestVideoBytes(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

inline std::string MakeTestVideoHeader(int width, int height, int frame_rate,
                                       std::uint32_t frame_count, std::uint32_t largest_frame) {
  std::string main_header;
  for (const std::uint32_t value :
       {static_cast<std::uint32_t>(1000000 / frame_rate), 0u, 0u, 0x10u, frame_count, 0u, 1u,
        largest_frame, static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height), 0u,
        0u, 0u, 0u}) {
    AppendTestVideoUint32(&main_header, value);
  }
  std::string stream_header = "vidsMJPG";
  for (const std::uint32_t value : {0u, 0u, 0u, 1u, static_cast<std::uint32_t>(frame_rate), 0u,
                                    frame_count, largest_frame, 0xFFFFFFFFu, 0u}) {
    AppendTestVideoUint32(&stream_header, value);
  }
  for (const std::uint16_t value :
       {std::uint16_t{0}, std::uint16_t{0}, static_cast<std::uint16_t>(width),
        static_cast<std::uint16_t>(height)}) {
    AppendTestVideoUint16(&stream_header, value);
  }
  std::string stream_format;
  AppendTestVideoUint32(&stream_format, 40u);
  AppendTestVideoUint32(&stream_format, static_cast<std::uint32_t>(width));
  AppendTestVideoUint32(&stream_format, static_cast<std::uint32_t>(height));
  AppendTestVideoUint16(&stream_format, 1);
  AppendTestVideoUint16(&stream_format, 24);
  stream_format += "MJPG";
  for (const std::uint32_t value :
       {static_cast<std::uint32_t>(width * height * 3), 0u, 0u, 0u, 0u}) {
    AppendTestVideoUint32(&stream_format, value);
  }
  return MakeTestVideoList(
      "hdrl", MakeTestVideoChunk("avih", main_header) +
                  MakeTestVideoList("strl", MakeTestVideoChunk("strh", stream_header) +
                                                MakeTestVideoChunk("strf", stream_format)));
}

inline void EncodeTestVideo(const std::vector<domain::frame::RgbImage>& frames, int frame_rate,
                            const std::filesystem::path& frame_directory,
                            const std::filesystem::path& video_path) {
  std::filesystem::create_directories(frame_directory);
  std::string movie;
  std::string index;
  std::uint32_t largest_frame = 0;
  for (std::size_t frame = 0; frame < frames.size(); ++frame) {
    const std::filesystem::path jpeg = frame_directory / ("src_" + std::to_string(frame) + ".jpg");
    if (!core::io::ImageWriter::Run(frames[frame], jpeg, 95)) {
      throw std::runtime_error("Could not write a staging JPEG.");
    }
    const std::string data = ReadTestVideoBytes(jpeg);
    index += "00dc";
    AppendTestVideoUint32(&index, 0x10u);
    AppendTestVideoUint32(&index, static_cast<std::uint32_t>(4 + movie.size()));
    AppendTestVideoUint32(&index, static_cast<std::uint32_t>(data.size()));
    movie += MakeTestVideoChunk("00dc", data);
    largest_frame = std::max(largest_frame, static_cast<std::uint32_t>(data.size()));
  }
  const std::string riff =
      "AVI " +
      MakeTestVideoHeader(frames.front().width(), frames.front().height(), frame_rate,
                          static_cast<std::uint32_t>(frames.size()), largest_frame) +
      MakeTestVideoList("movi", movie) + MakeTestVideoChunk("idx1", index);
  std::ofstream file(video_path, std::ios::binary | std::ios::trunc);
  const std::string container = MakeTestVideoChunk("RIFF", riff);
  file.write(container.data(), static_cast<std::streamsize>(container.size()));
  if (!file) {
    throw std::runtime_error("Could not write the test video.");
  }
}

}  // namespace phase::infrastructure::video::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_VIDEO_VIDEO_TEST_SUPPORT_H_
