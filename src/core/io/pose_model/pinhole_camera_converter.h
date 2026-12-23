#ifndef CORE_IO_POSE_MODEL_PINHOLE_CAMERA_CONVERTER_H_
#define CORE_IO_POSE_MODEL_PINHOLE_CAMERA_CONVERTER_H_

#include <cstddef>
#include <optional>

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class PinholeCameraConverter {
 public:
  static std::optional<domain::frame::PinholeCamera> Run(const domain::frame::SparseCamera& camera,
                                                         const domain::frame::SparseImage& image);

 private:
  static constexpr std::size_t kFullOpencvParameterCount_ = 12;
  static constexpr std::size_t kOpencvParameterCount_ = 8;
  static constexpr std::size_t kPinholeParameterCount_ = 4;
  static constexpr std::size_t kRadialParameterCount_ = 5;
  static constexpr std::size_t kSimpleRadialParameterCount_ = 4;
  static constexpr std::size_t kSimplePinholeParameterCount_ = 3;
  static bool HasNegligibleDistortion(const domain::frame::SparseCamera& camera,
                                      std::size_t first_distortion);

  static constexpr double kMaxNegligibleDistortion_ = 1e-9;
  static constexpr double kMinQuaternionNorm_ = 1e-12;
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_PINHOLE_CAMERA_CONVERTER_H_
