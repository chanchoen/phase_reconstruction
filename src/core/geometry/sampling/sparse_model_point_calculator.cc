#include "core/geometry/sampling/sparse_model_point_calculator.h"

#include <cstddef>
#include <numeric>
#include <vector>

namespace phase::core::geometry {

void SparseModelPointCalculator::Run(const domain::geometry::PointCloud& cloud,
                                     domain::frame::SparseModel* model) {
  const Eigen::Index count = cloud.size();
  model->set_point_positions(cloud.positions());
  if (cloud.has_colors()) {
    model->set_point_colors(cloud.colors());
  } else {
    model->point_colors().setConstant(count, 3, kMissingColorValue_);
  }
  model->point_errors() = Eigen::VectorXf::Constant(count, -1.0f);
  model->point_track_lengths() = Eigen::VectorXi::Zero(count);
  std::vector<std::uint64_t>& point_ids = model->point_ids();
  point_ids.resize(static_cast<std::size_t>(count));
  std::iota(point_ids.begin(), point_ids.end(), std::uint64_t{1});
}

}  // namespace phase::core::geometry
