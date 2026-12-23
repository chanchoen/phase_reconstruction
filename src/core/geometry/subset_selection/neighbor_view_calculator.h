#ifndef CORE_GEOMETRY_SUBSET_SELECTION_NEIGHBOR_VIEW_CALCULATOR_H_
#define CORE_GEOMETRY_SUBSET_SELECTION_NEIGHBOR_VIEW_CALCULATOR_H_

#include <cstddef>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class NeighborViewCalculator {
 public:
  static std::vector<std::vector<std::size_t>> Run(
      const std::vector<domain::frame::PinholeCamera>& cameras, std::size_t neighbor_count);

 private:
  static constexpr float kDirectionWeight_ = 2.0f;
  static constexpr float kMinSpread_ = 1e-9f;
  static constexpr Eigen::Index kViewAxis_ = 2;

  static float CalculateSpread(const std::vector<Eigen::Vector3f>& centers);
  static std::vector<std::size_t> SelectNearestViews(const std::vector<Eigen::Vector3f>& centers,
                                                     const std::vector<Eigen::Vector3f>& directions,
                                                     std::size_t view_index, float spread,
                                                     std::size_t neighbor_count);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SUBSET_SELECTION_NEIGHBOR_VIEW_CALCULATOR_H_
