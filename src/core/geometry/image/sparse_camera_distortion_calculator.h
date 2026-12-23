#ifndef CORE_GEOMETRY_IMAGE_SPARSE_CAMERA_DISTORTION_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_SPARSE_CAMERA_DISTORTION_CALCULATOR_H_

#include <cstddef>
#include <span>

#include "domain/frame/distorted_camera.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::geometry {

class SparseCameraDistortionCalculator {
 public:
  static domain::frame::LensDistortion Run(const domain::frame::SparseCamera& camera);

 private:
  static domain::frame::LensDistortion CalculateOpencvDistortion(
      std::span<const double> coefficients);
  static domain::frame::LensDistortion CalculateFullOpencvDistortion(
      std::span<const double> coefficients);

  static constexpr std::size_t kFullOpencvExtraOffset_ = 4;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_SPARSE_CAMERA_DISTORTION_CALCULATOR_H_
