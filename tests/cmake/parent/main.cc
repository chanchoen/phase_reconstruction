#include <iostream>

#include "core/io/ply/ply_header_reader.h"
#include "infrastructure/onnx/onnx_environment.h"
#include "infrastructure/video/video_frame_decoder_with_ffmpeg.h"
#include "wrapped_external/tbb_include.h"
#include "wrapped_external/tinyply_include.h"

#ifndef EIGEN_MPL2_ONLY
#error "The parent Eigen target must retain Phase's MPL-only policy."
#endif

int main() {
  tinyply::PlyFile ply;
  if (phase::core::io::PlyHeaderReader::ScalarSize(phase::core::io::PlyScalarType::kFloat32) != 4) {
    return 1;
  }
  tbb::task_arena arena;
  arena.initialize();
  phase::infrastructure::video::VideoFrameDecoderWithFfmpeg decoder;
  const auto ort = phase::infrastructure::onnx::OnnxEnvironment::runtime_version();
  const auto ffmpeg = decoder.ToolVersion();
  std::cout << "ORT " << ort << ", FFmpeg " << ffmpeg << '\n';
  return ort.empty() || ffmpeg.empty();
}
