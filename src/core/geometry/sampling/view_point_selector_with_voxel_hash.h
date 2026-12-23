#ifndef CORE_GEOMETRY_SAMPLING_VIEW_POINT_SELECTOR_WITH_VOXEL_HASH_H_
#define CORE_GEOMETRY_SAMPLING_VIEW_POINT_SELECTOR_WITH_VOXEL_HASH_H_

#include <cstddef>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ViewPointSelection {
 public:
  const std::vector<Eigen::Index>& rows() const;
  std::vector<Eigen::Index>& rows();
  void set_rows(const std::vector<Eigen::Index>& rows);
  float voxel_size() const;
  void set_voxel_size(float voxel_size);

 private:
  std::vector<Eigen::Index> rows_;
  float voxel_size_ = 0.0f;
};

class ViewPointSelectorWithVoxelHash {
 public:
  static ViewPointSelection Run(const Eigen::MatrixXf& positions, const Eigen::VectorXi& views,
                                float voxel_size, std::size_t max_voxel_count);

  static constexpr float kVoxelGrowth_ = 2.0f;
  static constexpr int kMaxGrowthCount_ = 6;

 private:
  static bool IsValidInput(const Eigen::MatrixXf& positions, const Eigen::VectorXi& views,
                           float voxel_size);
  static float CalculateVoxelSize(const Eigen::MatrixXf& positions, float voxel_size,
                                  std::size_t max_voxel_count);
  static std::vector<Eigen::Index> SelectViewsPerVoxel(const Eigen::MatrixXf& positions,
                                                       const Eigen::VectorXi& views,
                                                       float voxel_size);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_VIEW_POINT_SELECTOR_WITH_VOXEL_HASH_H_
