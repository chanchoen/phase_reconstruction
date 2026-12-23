#include "core/module/reconstruction/depth_estimation/sparse_point_cloud_merge_calculator.h"

#include <cstddef>

#include "core/geometry/sampling/point_budget_selector_with_voxel_hash.h"

namespace phase::core::module {

domain::frame::SparseModel SparsePointCloudMergeCalculator::Run(
    const domain::frame::SparseModel& sparse, const domain::geometry::PointCloud& cloud,
    float point_spacing, Eigen::Index point_budget) {
  return StackPoints(
      sparse, cloud,
      geometry::PointBudgetSelectorWithVoxelHash::Run(sparse.point_positions(), cloud.positions(),
                                                      point_budget, kVoxelGrowth_ * point_spacing)
          .rows());
}

domain::frame::SparseModel SparsePointCloudMergeCalculator::StackPoints(
    const domain::frame::SparseModel& sparse, const domain::geometry::PointCloud& cloud,
    const std::vector<Eigen::Index>& rows) {
  const Eigen::Index sfm_count = sparse.point_positions().rows();
  const Eigen::Index total = sfm_count + static_cast<Eigen::Index>(rows.size());
  domain::frame::SparseModel model;
  model.point_positions().resize(total, 3);
  if (sfm_count > 0) {
    model.point_positions().topRows(sfm_count) = sparse.point_positions();
  }
  for (std::size_t kept = 0; kept < rows.size(); ++kept) {
    model.point_positions().row(sfm_count + static_cast<Eigen::Index>(kept)) =
        cloud.positions().row(rows[kept]);
  }
  if (sparse.point_errors().size() == sfm_count) {
    model.point_errors() = Eigen::VectorXf::Zero(total);
    model.point_errors().head(sfm_count) = sparse.point_errors();
  }
  StackColors(sparse, cloud, rows, &model);
  return model;
}

void SparsePointCloudMergeCalculator::StackColors(const domain::frame::SparseModel& sparse,
                                                  const domain::geometry::PointCloud& cloud,
                                                  const std::vector<Eigen::Index>& rows,
                                                  domain::frame::SparseModel* model) {
  const Eigen::Index sfm_count = sparse.point_positions().rows();
  if (sparse.point_colors().rows() != sfm_count || !cloud.has_colors()) {
    return;
  }
  model->point_colors().resize(sfm_count + static_cast<Eigen::Index>(rows.size()), 3);
  model->point_colors().topRows(sfm_count) = sparse.point_colors();
  for (std::size_t kept = 0; kept < rows.size(); ++kept) {
    model->point_colors().row(sfm_count + static_cast<Eigen::Index>(kept)) =
        cloud.colors().row(rows[kept]);
  }
}

}  // namespace phase::core::module
