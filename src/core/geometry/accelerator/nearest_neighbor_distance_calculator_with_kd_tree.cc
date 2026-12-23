#include "core/geometry/accelerator/nearest_neighbor_distance_calculator_with_kd_tree.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <vector>

#include "wrapped_external/nanoflann_include.h"
#include "wrapped_external/tbb_include.h"

namespace phase::core::geometry {

std::shared_ptr<Eigen::MatrixXf> NearestNeighborDistanceCalculatorWithKdTree::Run(
    const Eigen::MatrixXf& points, int neighbor_count) {
  if (neighbor_count < 1) {
    return nullptr;
  }
  if (points.rows() == 0 && (points.cols() == 0 || points.cols() == 3)) {
    return std::make_shared<Eigen::MatrixXf>(0, 0);
  }
  if (points.cols() != 3 || !points.allFinite() ||
      points.rows() > static_cast<Eigen::Index>(std::numeric_limits<int>::max())) {
    return nullptr;
  }

  const Eigen::Index count = points.rows();
  const Eigen::Index result_count =
      std::min<Eigen::Index>(static_cast<Eigen::Index>(neighbor_count), count - 1);
  std::shared_ptr<Eigen::MatrixXf> distances =
      std::make_shared<Eigen::MatrixXf>(count, result_count);
  if (result_count == 0) {
    return distances;
  }

  using KdTree = nanoflann::KDTreeEigenMatrixAdaptor<PointMatrix, 3, nanoflann::metric_L2_Simple>;
  const PointMatrix positions = points.cast<double>();
  const KdTree tree(3, std::cref(positions));
  const std::size_t query_count = static_cast<std::size_t>(result_count) + 1;
  tbb::parallel_for(
      tbb::blocked_range<Eigen::Index>(0, count, kQueriesPerTask_),
      [&positions, &tree, query_count, result_count,
       &distances](const tbb::blocked_range<Eigen::Index>& queries) {
        std::vector<Eigen::Index> found;
        std::vector<double> found_distances(query_count);
        std::vector<double> squared_distances;
        squared_distances.reserve(query_count);
        for (Eigen::Index query = queries.begin(); query < queries.end(); ++query) {
          found.resize(query_count);
          const std::size_t found_count = tree.index_->knnSearch(
              positions.row(query).data(), query_count, found.data(), found_distances.data());
          found.resize(found_count);
          WriteRow(positions, query, found, result_count, &squared_distances, distances.get());
        }
      });
  return distances;
}

void NearestNeighborDistanceCalculatorWithKdTree::WriteRow(
    const PointMatrix& positions, Eigen::Index query, const std::vector<Eigen::Index>& found,
    Eigen::Index result_count, std::vector<double>* squared_distances, Eigen::MatrixXf* distances) {
  const Eigen::Vector3d point = positions.row(query).transpose();
  const std::vector<Eigen::Index>::const_iterator self =
      std::find(found.begin(), found.end(), query);
  const std::vector<Eigen::Index>::const_iterator skipped =
      self != found.end() ? self : found.end() - 1;
  squared_distances->clear();
  for (std::vector<Eigen::Index>::const_iterator other = found.begin(); other != found.end();
       ++other) {
    if (other == skipped) {
      continue;
    }
    const Eigen::Vector3d offset = positions.row(*other).transpose() - point;
    squared_distances->push_back(offset.squaredNorm());
  }
  std::sort(squared_distances->begin(), squared_distances->end());
  for (Eigen::Index column = 0; column < result_count; ++column) {
    (*distances)(query, column) =
        static_cast<float>(std::sqrt((*squared_distances)[static_cast<std::size_t>(column)]));
  }
}

}  // namespace phase::core::geometry
