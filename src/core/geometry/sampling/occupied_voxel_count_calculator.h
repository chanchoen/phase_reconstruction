#ifndef CORE_GEOMETRY_SAMPLING_OCCUPIED_VOXEL_COUNT_CALCULATOR_H_
#define CORE_GEOMETRY_SAMPLING_OCCUPIED_VOXEL_COUNT_CALCULATOR_H_

#include <cstddef>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class OccupiedVoxelCountCalculator {
 public:
  static std::size_t Run(const Eigen::MatrixXf& points, float voxel_size);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_OCCUPIED_VOXEL_COUNT_CALCULATOR_H_
