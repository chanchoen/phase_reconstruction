#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_FOCAL_LENGTH_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_FOCAL_LENGTH_CALCULATOR_H_

#include <cstddef>
#include <vector>

#include "domain/frame/sparse_model.h"
#include "domain/sfm/view_graph.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ViewGraphFocalLengthCalculator {
 public:
  static std::vector<domain::frame::SparseCamera> Run(const domain::sfm::ViewGraph& graph);

 private:
  struct PairConstraint {
    std::size_t first_camera = 0;
    std::size_t second_camera = 0;
    Eigen::Matrix3d folded_fundamental = Eigen::Matrix3d::Zero();
  };

  static std::vector<PairConstraint> CalculateConstraints(const domain::sfm::ViewGraph& graph);
  static Eigen::Matrix3d CalculatePrincipalPointShift(const domain::frame::SparseCamera& camera);
  static std::vector<double> CalculateFocalLengths(const domain::sfm::ViewGraph& graph,
                                                   const std::vector<PairConstraint>& constraints);
  static std::vector<double> ReadFocalLengths(
      const std::vector<domain::frame::SparseCamera>& cameras);
  static bool IsEstimated(const domain::sfm::ViewGraph& graph, std::size_t camera);
  static double MinimizeFocalLength(std::size_t camera,
                                    const std::vector<PairConstraint>& constraints,
                                    const std::vector<double>& focal_lengths);
  static double CalculateCost(std::size_t camera, double focal_length,
                              const std::vector<PairConstraint>& constraints,
                              const std::vector<double>& focal_lengths);
  static double CalculateSquaredEssentialResidual(const Eigen::Matrix3d& folded_fundamental,
                                                  double first_focal_length,
                                                  double second_focal_length);
  static std::vector<domain::frame::SparseCamera> WriteFocalLengths(
      const domain::sfm::ViewGraph& graph, const std::vector<double>& focal_lengths);
  static void WriteFocalLength(double focal_length, domain::frame::SparseCamera* camera);

  static constexpr double kLowerRatio_ = 0.1;
  static constexpr double kUpperRatio_ = 10.0;
  static constexpr std::size_t kGridSize_ = 160;
  static constexpr std::size_t kGoldenSectionIterationCount_ = 40;
  static constexpr std::size_t kMaxRoundCount_ = 5;
  static constexpr double kRelativeTolerance_ = 1e-4;
  static constexpr double kCauchyScale_ = 0.02;
  static constexpr double kMinSquaredNorm_ = 1e-24;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_FOCAL_LENGTH_CALCULATOR_H_
