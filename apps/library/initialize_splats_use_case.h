#ifndef APPS_LIBRARY_INITIALIZE_SPLATS_USE_CASE_H_
#define APPS_LIBRARY_INITIALIZE_SPLATS_USE_CASE_H_

#include <cstddef>
#include <optional>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/sparse_model.h"
#include "domain/geometry/point_cloud.h"
#include "domain/splat/gaussian_set.h"

namespace phase::apps::library {

class InitializedSplats {
 public:
  const domain::splat::GaussianSet& gaussians() const;
  domain::splat::GaussianSet& gaussians();
  const std::optional<std::size_t>& dense_point_count() const;
  void set_dense_point_count(const std::optional<std::size_t>& dense_point_count);

 private:
  domain::splat::GaussianSet gaussians_;
  std::optional<std::size_t> dense_point_count_;
};

class InitializeSplatsUseCase {
 public:
  static InitializedSplats Run(const domain::frame::SparseModel& sparse,
                               const domain::geometry::PointCloud* dense_points,
                               float point_spacing, Eigen::Index point_budget);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_INITIALIZE_SPLATS_USE_CASE_H_
