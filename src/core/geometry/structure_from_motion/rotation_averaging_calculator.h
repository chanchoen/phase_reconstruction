#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_ROTATION_AVERAGING_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_ROTATION_AVERAGING_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "domain/sfm/view_graph.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class RotationAveragingCalculator {
 public:
  static std::vector<Eigen::Matrix3d> Run(const domain::sfm::ViewGraph& graph,
                                          const std::vector<std::uint8_t>& is_valid_pair,
                                          const std::vector<std::uint8_t>& is_registered);

 private:
  struct Edge {
    std::size_t first = 0;
    std::size_t second = 0;
    Eigen::Matrix3d rotation = Eigen::Matrix3d::Identity();
    double weight = 0.0;
  };

  using Rows = Eigen::Matrix<double, Eigen::Dynamic, 3>;

  static std::vector<Edge> CollectEdges(const domain::sfm::ViewGraph& graph,
                                        const std::vector<std::uint8_t>& is_valid_pair,
                                        const std::vector<std::uint8_t>& is_registered);
  static std::vector<Eigen::Matrix3d> InitializeWithSpanningTree(const std::vector<Edge>& edges,
                                                                 std::size_t image_count,
                                                                 std::size_t root);
  static std::vector<std::size_t> SelectSpanningTree(const std::vector<Edge>& edges,
                                                     std::size_t image_count);
  static void RefineWithLeastAbsoluteDeviations(const std::vector<Edge>& edges,
                                                const std::vector<std::uint8_t>& is_registered,
                                                std::size_t root,
                                                std::vector<Eigen::Matrix3d>* rotations);
  static Rows SolveLeastAbsoluteDeviations(const std::vector<Edge>& edges,
                                           const Eigen::LLT<Eigen::MatrixXd>& laplacian,
                                           const Rows& residuals, std::size_t max_iteration_count);
  static void RefineWithReweightedLeastSquares(const std::vector<Edge>& edges,
                                               const std::vector<std::uint8_t>& is_registered,
                                               std::size_t root,
                                               std::vector<Eigen::Matrix3d>* rotations);
  static Eigen::MatrixXd CalculateLaplacian(const std::vector<Edge>& edges,
                                            const Eigen::VectorXd& weights,
                                            const std::vector<std::uint8_t>& is_registered,
                                            std::size_t root);
  static Rows CalculateResiduals(const std::vector<Edge>& edges,
                                 const std::vector<Eigen::Matrix3d>& rotations);
  static Rows CalculateEdgeDifferences(const std::vector<Edge>& edges, const Rows& steps);
  static Rows CalculateImageSums(const std::vector<Edge>& edges, const Rows& values,
                                 std::size_t image_count);
  static double ApplySteps(const Rows& steps, const std::vector<std::uint8_t>& is_registered,
                           std::vector<Eigen::Matrix3d>* rotations);

  static constexpr std::size_t kMaxLeastAbsoluteIterationCount_ = 10;
  static constexpr std::size_t kFirstInnerIterationCount_ = 10;
  static constexpr std::size_t kMaxInnerIterationCount_ = 100;
  static constexpr std::size_t kInnerIterationGrowth_ = 2;
  static constexpr double kShrinkage_ = 1.0;
  static constexpr double kAbsoluteTolerance_ = 1e-4;
  static constexpr double kRelativeTolerance_ = 1e-2;
  static constexpr std::size_t kMaxReweightedIterationCount_ = 100;
  static constexpr double kStepConvergenceRadians_ = 1e-3;
  static constexpr double kLossSigmaDegrees_ = 5.0;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_ROTATION_AVERAGING_CALCULATOR_H_
