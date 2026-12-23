#ifndef CORE_GEOMETRY_IMAGE_UNDISTORTED_VIEW_KEY_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_UNDISTORTED_VIEW_KEY_CALCULATOR_H_

#include <string>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::geometry {

class UndistortedViewKeyCalculator {
 public:
  static std::string Run(const domain::frame::SparseCamera& camera,
                         const UndistortedPinholeIntrinsics& intrinsics, int max_long_side);

 private:
  static constexpr int kKeyPrecision_ = 17;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_UNDISTORTED_VIEW_KEY_CALCULATOR_H_
