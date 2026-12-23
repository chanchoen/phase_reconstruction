#ifndef CORE_GEOMETRY_SAMPLING_POINT_BUDGET_SELECTOR_WITH_VOXEL_HASH_H_
#define CORE_GEOMETRY_SAMPLING_POINT_BUDGET_SELECTOR_WITH_VOXEL_HASH_H_

#include <cstddef>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class PointBudgetSelection {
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

class PointBudgetSelectorWithVoxelHash {
 public:
  static PointBudgetSelection Run(const Eigen::MatrixXf& fixed_points,
                                  const Eigen::MatrixXf& candidates, Eigen::Index budget,
                                  float start_voxel_size);

  static constexpr float kVoxelGrowthLimit_ = 64.0f;
  static constexpr float kSupportShare_ = 0.25f;

 private:
  static constexpr int kSearchRoundCount_ = 12;

  struct Cell {
    Eigen::Index first_candidate = -1;
    Eigen::Index point_count = 0;
    bool is_fixed = false;
  };

  static bool IsValidInput(const Eigen::MatrixXf& fixed_points, const Eigen::MatrixXf& candidates,
                           Eigen::Index budget, float start_voxel_size);
  static float CalculateVoxelSizeWithinBudget(const Eigen::MatrixXf& fixed_points,
                                              const Eigen::MatrixXf& candidates, std::size_t room,
                                              float start_voxel_size);
  static std::vector<Eigen::Index> SelectOnePerVoxel(const Eigen::MatrixXf& fixed_points,
                                                     const Eigen::MatrixXf& candidates,
                                                     float voxel_size);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_POINT_BUDGET_SELECTOR_WITH_VOXEL_HASH_H_
