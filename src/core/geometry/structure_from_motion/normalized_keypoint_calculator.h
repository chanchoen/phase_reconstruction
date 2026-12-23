#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_NORMALIZED_KEYPOINT_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_NORMALIZED_KEYPOINT_CALCULATOR_H_

#include <cstddef>
#include <optional>

#include "domain/frame/distorted_camera.h"
#include "domain/frame/sparse_model.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class NormalizedKeypointCalculator {
 public:
  static std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> Run(
      const domain::frame::SparseCamera& camera,
      const Eigen::Matrix<float, Eigen::Dynamic, 2>& keypoints);

 private:
  struct Intrinsics {
    double focal_x = 1.0;
    double focal_y = 1.0;
    double center_x = 0.0;
    double center_y = 0.0;
    domain::frame::LensDistortion distortion;
  };

  static std::optional<Intrinsics> CalculateIntrinsics(const domain::frame::SparseCamera& camera);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_NORMALIZED_KEYPOINT_CALCULATOR_H_
