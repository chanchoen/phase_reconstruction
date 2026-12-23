#ifndef CORE_GEOMETRY_SAMPLING_VIEW_SUPPORTED_POINT_ROW_CALCULATOR_WITH_VOXEL_HASH_H_
#define CORE_GEOMETRY_SAMPLING_VIEW_SUPPORTED_POINT_ROW_CALCULATOR_WITH_VOXEL_HASH_H_

#include <cstddef>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ViewSupportedPointRowCalculatorWithVoxelHash {
 public:
  static std::vector<Eigen::Index> Run(const Eigen::MatrixXf& positions,
                                       const Eigen::VectorXi& view_indices, float voxel_size,
                                       std::size_t min_view_count);

 private:
  static bool IsValidInput(const Eigen::MatrixXf& positions, const Eigen::VectorXi& view_indices,
                           float voxel_size);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_VIEW_SUPPORTED_POINT_ROW_CALCULATOR_WITH_VOXEL_HASH_H_
