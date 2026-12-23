#ifndef CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_SPARSE_POINT_CLOUD_MERGE_CALCULATOR_H_
#define CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_SPARSE_POINT_CLOUD_MERGE_CALCULATOR_H_

#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/sparse_model.h"
#include "domain/geometry/point_cloud.h"

namespace phase::core::module {

class SparsePointCloudMergeCalculator {
 public:
  static domain::frame::SparseModel Run(const domain::frame::SparseModel& sparse,
                                        const domain::geometry::PointCloud& cloud,
                                        float point_spacing, Eigen::Index point_budget);

  static constexpr Eigen::Index kDefaultPointBudget_ = 200000;
  static constexpr float kVoxelGrowth_ = 2.0f;

 private:
  static domain::frame::SparseModel StackPoints(const domain::frame::SparseModel& sparse,
                                                const domain::geometry::PointCloud& cloud,
                                                const std::vector<Eigen::Index>& rows);
  static void StackColors(const domain::frame::SparseModel& sparse,
                          const domain::geometry::PointCloud& cloud,
                          const std::vector<Eigen::Index>& rows, domain::frame::SparseModel* model);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_SPARSE_POINT_CLOUD_MERGE_CALCULATOR_H_
