#include "core/io/arkit/lz4_depth_stream_reader.h"

#include <climits>
#include <cmath>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

#include "core/io/compression/lz4_block_converter.h"

namespace phase::core::io {

std::size_t DepthStreamReadResult::frame_count() const {
  return frame_count_;
}

void DepthStreamReadResult::set_frame_count(std::size_t frame_count) {
  frame_count_ = frame_count;
}

int DepthStreamReadResult::width() const {
  return width_;
}

void DepthStreamReadResult::set_width(int width) {
  width_ = width;
}

int DepthStreamReadResult::height() const {
  return height_;
}

void DepthStreamReadResult::set_height(int height) {
  height_ = height;
}

const std::vector<Eigen::MatrixXf>& DepthStreamReadResult::depths() const {
  return depths_;
}

std::vector<Eigen::MatrixXf>& DepthStreamReadResult::depths() {
  return depths_;
}

void DepthStreamReadResult::set_depths(const std::vector<Eigen::MatrixXf>& depths) {
  depths_ = depths;
}

DepthStreamReadResult Lz4DepthStreamReader::Run(const std::vector<std::uint8_t>& stream,
                                                const std::vector<std::size_t>& frame_indices,
                                                double width_over_height) {
  const std::vector<Record> records = ReadRecords(stream);
  DepthStreamReadResult result;
  result.set_frame_count(records.size());
  if (records.empty()) {
    throw std::runtime_error("The depth stream holds no frame.");
  }
  std::size_t expected_bytes = 0;
  int width = 0;
  int height = 0;
  std::vector<Eigen::MatrixXf>& depths = result.depths();
  for (const auto& index : frame_indices) {
    if (index >= records.size()) {
      throw std::runtime_error("The depth stream has " + std::to_string(records.size()) +
                               " frames; frame " + std::to_string(index) + " is not among them.");
    }
    const std::vector<std::uint8_t> bytes = ReadFrame(stream, records[index], index);
    if (width == 0) {
      InferResolution(bytes.size(), width_over_height, &width, &height);
      result.set_width(width);
      result.set_height(height);
      expected_bytes = bytes.size();
    } else if (bytes.size() != expected_bytes) {
      throw std::runtime_error("The depth stream has frames of different sizes (frame " +
                               std::to_string(index) + ").");
    }
    Eigen::MatrixXf depth(height, width);
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        const std::size_t at = 2 * (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                                    static_cast<std::size_t>(x));
        const std::uint16_t millimeters = static_cast<std::uint16_t>(
            bytes[at] | (static_cast<std::uint16_t>(bytes[at + 1]) << CHAR_BIT));
        depth(y, x) = static_cast<float>(millimeters) * kMetersPerMillimeter_;
      }
    }
    depths.push_back(std::move(depth));
  }
  return result;
}

std::vector<Lz4DepthStreamReader::Record> Lz4DepthStreamReader::ReadRecords(
    const std::vector<std::uint8_t>& stream) {
  const std::uint64_t stream_size = stream.size();
  std::vector<Record> records;
  std::uint64_t offset = 0;
  while (offset < stream_size) {
    if (stream_size - offset < kRecordHeaderBytes_) {
      throw std::runtime_error("The depth stream ends inside a frame header.");
    }
    const std::uint8_t* header = stream.data() + offset;
    const std::uint32_t size = static_cast<std::uint32_t>(header[0]) |
                               (static_cast<std::uint32_t>(header[1]) << CHAR_BIT) |
                               (static_cast<std::uint32_t>(header[2]) << (2 * CHAR_BIT)) |
                               (static_cast<std::uint32_t>(header[3]) << (3 * CHAR_BIT));
    if (size == 0 || size > stream_size - offset - kRecordHeaderBytes_) {
      throw std::runtime_error("The depth stream is truncated or not a depth stream (frame " +
                               std::to_string(records.size()) + ").");
    }
    Record record;
    record.offset = offset + kRecordHeaderBytes_;
    record.size = size;
    records.push_back(record);
    offset += kRecordHeaderBytes_ + static_cast<std::uint64_t>(size);
  }
  return records;
}

std::vector<std::uint8_t> Lz4DepthStreamReader::ReadFrame(const std::vector<std::uint8_t>& stream,
                                                          const Record& record, std::size_t index) {
  std::optional<std::vector<std::uint8_t>> bytes = Lz4BlockConverter::Run(
      std::span<const std::uint8_t>(stream.data() + record.offset, record.size), kMaxFrameBytes_);
  if (!bytes.has_value() || bytes->empty() || bytes->size() % 2 != 0) {
    throw std::runtime_error("Depth frame " + std::to_string(index) +
                             " of the depth stream is not a valid LZ4 block of 16-bit depths.");
  }
  return std::move(*bytes);
}

void Lz4DepthStreamReader::InferResolution(std::size_t byte_count, double width_over_height,
                                           int* width, int* height) {
  const double pixel_count = static_cast<double>(byte_count / 2);
  if (!(width_over_height > 0.0) || !std::isfinite(width_over_height)) {
    throw std::invalid_argument("The depth aspect ratio must be positive.");
  }
  const long rows = std::lround(std::sqrt(pixel_count / width_over_height));
  if (rows <= 0 || (byte_count / 2) % static_cast<std::size_t>(rows) != 0) {
    throw std::runtime_error("The depth frames (" + std::to_string(byte_count / 2) +
                             " pixels) do not fit the color frames' aspect ratio.");
  }
  const long columns = static_cast<long>((byte_count / 2) / static_cast<std::size_t>(rows));
  const double aspect = static_cast<double>(columns) / static_cast<double>(rows);
  if (std::abs(aspect / width_over_height - 1.0) > kAspectTolerance_) {
    throw std::runtime_error("The depth frames (" + std::to_string(columns) + " x " +
                             std::to_string(rows) +
                             ") do not have the color frames' aspect ratio.");
  }
  *width = static_cast<int>(columns);
  *height = static_cast<int>(rows);
}

}  // namespace phase::core::io
