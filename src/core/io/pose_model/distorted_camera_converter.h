#ifndef CORE_IO_POSE_MODEL_DISTORTED_CAMERA_CONVERTER_H_
#define CORE_IO_POSE_MODEL_DISTORTED_CAMERA_CONVERTER_H_

#include <optional>

#include "domain/frame/distorted_camera.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class DistortedCameraConverter {
 public:
  static std::optional<domain::frame::DistortedCamera> Run(
      const domain::frame::SparseCamera& camera, const domain::frame::SparseImage& image);

  static bool IsDistorted(const domain::frame::SparseCamera& camera);

  static constexpr double kMaxNegligibleDistortion_ = 1e-9;

 private:
  static bool IsConvertible(const domain::frame::SparseCamera& camera);
  static domain::frame::SparseCamera PinholeCameraOf(const domain::frame::SparseCamera& camera);
  static domain::frame::LensDistortion CalculateDistortion(
      const domain::frame::SparseCamera& camera);
  static bool IsNegligible(const domain::frame::LensDistortion& distortion);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_DISTORTED_CAMERA_CONVERTER_H_
