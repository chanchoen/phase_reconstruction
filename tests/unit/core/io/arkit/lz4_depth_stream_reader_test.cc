#include "core/io/arkit/lz4_depth_stream_reader.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "test_support/trajectory_test_support.h"

namespace phase::core::io {

static Eigen::MatrixXf Ramp(int width, int height, float base) {
  Eigen::MatrixXf depth(height, width);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      depth(y, x) = base + 0.001f * static_cast<float>(x + 10 * y);
    }
  }
  return depth;
}

TEST(Lz4DepthStreamReader, ReadsRequestedFramesInMetersAndInfersTheResolution) {
  const std::vector<Eigen::MatrixXf> frames = {Ramp(8, 6, 1.0f), Ramp(8, 6, 2.0f),
                                               Ramp(8, 6, 3.0f)};
  const DepthStreamReadResult result =
      Lz4DepthStreamReader::Run(test_support::DepthStreamBytes(frames), {2, 0}, 4.0 / 3.0);
  EXPECT_EQ(result.frame_count(), 3u);
  EXPECT_EQ(result.width(), 8);
  EXPECT_EQ(result.height(), 6);
  ASSERT_EQ(result.depths().size(), 2u);
  EXPECT_TRUE(result.depths()[0].isApprox(frames[2], 1e-6f));
  EXPECT_TRUE(result.depths()[1].isApprox(frames[0], 1e-6f));
  EXPECT_FLOAT_EQ(result.depths()[0](5, 7), 3.0f + 0.001f * 57.0f);
}

TEST(Lz4DepthStreamReader, RejectsBrokenStreams) {
  EXPECT_THROW(Lz4DepthStreamReader::Run({}, {0}, 1.0), std::runtime_error);

  std::vector<std::uint8_t> stream = test_support::DepthStreamBytes({Ramp(8, 6, 1.0f)});
  EXPECT_THROW(Lz4DepthStreamReader::Run(stream, {1}, 4.0 / 3.0), std::runtime_error);
  EXPECT_THROW(Lz4DepthStreamReader::Run(stream, {0}, 16.0 / 9.0), std::runtime_error);

  stream.push_back(0x10);
  stream.push_back(0x00);
  EXPECT_THROW(Lz4DepthStreamReader::Run(stream, {0}, 4.0 / 3.0), std::runtime_error);

  const std::vector<std::uint8_t> corrupt = {4, 0, 0, 0, 0x10, 'a', 0x05, 0x00};
  EXPECT_THROW(Lz4DepthStreamReader::Run(corrupt, {0}, 1.0), std::runtime_error);
}

TEST(Lz4DepthStreamReader, RejectsFramesOfDifferentSizes) {
  EXPECT_THROW(
      Lz4DepthStreamReader::Run(
          test_support::DepthStreamBytes({Ramp(8, 6, 1.0f), Ramp(4, 3, 1.0f)}), {0, 1}, 4.0 / 3.0),
      std::runtime_error);
}

}  // namespace phase::core::io
