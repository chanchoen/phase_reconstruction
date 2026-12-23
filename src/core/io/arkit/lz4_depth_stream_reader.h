#ifndef CORE_IO_ARKIT_LZ4_DEPTH_STREAM_READER_H_
#define CORE_IO_ARKIT_LZ4_DEPTH_STREAM_READER_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::io {

class DepthStreamReadResult {
 public:
  std::size_t frame_count() const;
  void set_frame_count(std::size_t frame_count);
  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  const std::vector<Eigen::MatrixXf>& depths() const;
  std::vector<Eigen::MatrixXf>& depths();
  void set_depths(const std::vector<Eigen::MatrixXf>& depths);

 private:
  std::size_t frame_count_ = 0;
  int width_ = 0;
  int height_ = 0;
  std::vector<Eigen::MatrixXf> depths_;
};

class Lz4DepthStreamReader {
 public:
  static DepthStreamReadResult Run(const std::vector<std::uint8_t>& stream,
                                   const std::vector<std::size_t>& frame_indices,
                                   double width_over_height);

 private:
  static constexpr double kAspectTolerance_ = 0.01;
  static constexpr std::uint64_t kRecordHeaderBytes_ = 4;
  struct Record {
    std::uint64_t offset = 0;
    std::uint32_t size = 0;
  };

  static std::vector<Record> ReadRecords(const std::vector<std::uint8_t>& stream);
  static std::vector<std::uint8_t> ReadFrame(const std::vector<std::uint8_t>& stream,
                                             const Record& record, std::size_t index);
  static void InferResolution(std::size_t byte_count, double width_over_height, int* width,
                              int* height);

  static constexpr std::size_t kMaxFrameBytes_ = std::size_t{64} << 20;
  static constexpr float kMetersPerMillimeter_ = 0.001f;
};

}  // namespace phase::core::io

#endif  // CORE_IO_ARKIT_LZ4_DEPTH_STREAM_READER_H_
