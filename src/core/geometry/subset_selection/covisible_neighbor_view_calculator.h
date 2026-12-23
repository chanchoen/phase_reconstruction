#ifndef CORE_GEOMETRY_SUBSET_SELECTION_COVISIBLE_NEIGHBOR_VIEW_CALCULATOR_H_
#define CORE_GEOMETRY_SUBSET_SELECTION_COVISIBLE_NEIGHBOR_VIEW_CALCULATOR_H_

#include <cstddef>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class CovisibleNeighborViewCalculator {
 public:
  static std::vector<std::vector<std::size_t>> Run(
      const std::vector<domain::frame::PinholeCamera>& cameras, const Eigen::MatrixXf& points,
      const std::vector<std::vector<Eigen::Index>>& view_point_rows, std::size_t neighbor_count);

 private:
  static constexpr int kMinSharedPointCount_ = 20;
  static constexpr std::size_t kFallbackCandidateFactor_ = 2;

  struct Covisibility {
    Eigen::MatrixXi shared_counts;
    Eigen::MatrixXd parallax_sums;
  };

  static bool HasObservations(const std::vector<domain::frame::PinholeCamera>& cameras,
                              const Eigen::MatrixXf& points,
                              const std::vector<std::vector<Eigen::Index>>& view_point_rows);
  static Covisibility CalculateCovisibility(
      const std::vector<domain::frame::PinholeCamera>& cameras, const Eigen::MatrixXf& points,
      const std::vector<std::vector<Eigen::Index>>& view_point_rows);
  static std::vector<std::vector<std::size_t>> CalculatePointViews(
      Eigen::Index point_count, const std::vector<std::vector<Eigen::Index>>& view_point_rows);
  static void AccumulatePoint(const Eigen::Vector3f& point, const std::vector<std::size_t>& views,
                              const std::vector<Eigen::Vector3f>& centers,
                              std::vector<Eigen::Vector3d>* rays, Covisibility* covisibility);
  static std::vector<std::size_t> SelectViews(const Covisibility& covisibility,
                                              std::size_t view_index, std::size_t neighbor_count,
                                              const std::vector<std::size_t>& fallback_views);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SUBSET_SELECTION_COVISIBLE_NEIGHBOR_VIEW_CALCULATOR_H_
