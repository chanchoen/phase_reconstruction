#ifndef CORE_GEOMETRY_ACCELERATOR_NEAREST_NEIGHBOR_DISTANCE_CALCULATOR_WITH_KD_TREE_H_
#define CORE_GEOMETRY_ACCELERATOR_NEAREST_NEIGHBOR_DISTANCE_CALCULATOR_WITH_KD_TREE_H_

#include <cstddef>
#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class NearestNeighborDistanceCalculatorWithKdTree {
 public:
  static std::shared_ptr<Eigen::MatrixXf> Run(const Eigen::MatrixXf& points, int neighbor_count);

 private:
  using PointMatrix = Eigen::Matrix<double, Eigen::Dynamic, 3, Eigen::RowMajor>;

  static void WriteRow(const PointMatrix& positions, Eigen::Index query,
                       const std::vector<Eigen::Index>& found, Eigen::Index result_count,
                       std::vector<double>* squared_distances, Eigen::MatrixXf* distances);

  static constexpr std::size_t kQueriesPerTask_ = 512;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_ACCELERATOR_NEAREST_NEIGHBOR_DISTANCE_CALCULATOR_WITH_KD_TREE_H_
