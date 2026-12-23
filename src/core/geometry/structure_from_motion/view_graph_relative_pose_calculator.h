#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_RELATIVE_POSE_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_RELATIVE_POSE_CALCULATOR_H_

#include <cstddef>
#include <vector>

#include "domain/sfm/view_graph.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ViewGraphRelativePoseCalculator {
 public:
  static std::vector<domain::sfm::ViewGraphPair> Run(const domain::sfm::ViewGraph& graph);

  static constexpr std::size_t kMinInlierCount_ = 30;
  static constexpr double kMinInlierRatio_ = 0.25;

 private:
  using Points = Eigen::Matrix<double, Eigen::Dynamic, 2>;

  static std::vector<Points> NormalizeKeypoints(const domain::sfm::ViewGraph& graph);
  static domain::sfm::ViewGraphPair EstimatePair(const domain::sfm::ViewGraphPair& pair,
                                                 const std::vector<Points>& normalized,
                                                 std::size_t pair_index);
  static bool IsEstimable(const domain::sfm::ViewGraphPair& pair,
                          const std::vector<Points>& normalized);
  static bool IsUsableConfiguration(domain::sfm::TwoViewConfiguration configuration);
  static domain::sfm::ViewGraphPair CopyAsInvalid(const domain::sfm::ViewGraphPair& pair);

  static constexpr std::size_t kPairsPerTask_ = 8;
  static constexpr std::size_t kImagesPerTask_ = 4;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_RELATIVE_POSE_CALCULATOR_H_
