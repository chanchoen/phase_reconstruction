#include "apps/library/initialize_splats_use_case.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "core/geometry/splatting/gaussian_set_initializer_with_sfm_points.h"
#include "core/module/reconstruction/depth_estimation/sparse_point_cloud_merge_calculator.h"

namespace phase::apps::library {

const domain::splat::GaussianSet& InitializedSplats::gaussians() const {
  return gaussians_;
}

domain::splat::GaussianSet& InitializedSplats::gaussians() {
  return gaussians_;
}

const std::optional<std::size_t>& InitializedSplats::dense_point_count() const {
  return dense_point_count_;
}

void InitializedSplats::set_dense_point_count(const std::optional<std::size_t>& dense_point_count) {
  dense_point_count_ = dense_point_count;
}

InitializedSplats InitializeSplatsUseCase::Run(const domain::frame::SparseModel& sparse,
                                               const domain::geometry::PointCloud* dense_points,
                                               float point_spacing, Eigen::Index point_budget) {
  if (sparse.point_positions().rows() == 0) {
    throw std::runtime_error("The sparse points are empty; there is nothing to start from.");
  }
  InitializedSplats initialized;
  std::optional<domain::frame::SparseModel> merged;
  if (dense_points != nullptr && dense_points->size() > 0 && dense_points->has_colors() &&
      point_spacing > 0.0f) {
    merged = core::module::SparsePointCloudMergeCalculator::Run(sparse, *dense_points,
                                                                point_spacing, point_budget);
    initialized.set_dense_point_count(static_cast<std::size_t>(merged->point_positions().rows() -
                                                               sparse.point_positions().rows()));
  }
  const domain::frame::SparseModel& model = merged.has_value() ? *merged : sparse;
  const core::geometry::SfmPointInitialization initialization =
      core::geometry::GaussianSetInitializerWithSfmPoints::Run(
          model.point_positions(), model.point_colors(), model.point_errors(),
          core::geometry::SfmPointInitializationOptions());
  if (initialization.failure() != core::geometry::SfmPointInitializationFailure::kNone ||
      initialization.gaussians() == nullptr) {
    throw std::runtime_error("The start Gaussians could not be made from the points (code " +
                             std::to_string(static_cast<int>(initialization.failure())) + ").");
  }
  initialized.gaussians() = std::move(*initialization.gaussians());
  return initialized;
}

}  // namespace phase::apps::library
