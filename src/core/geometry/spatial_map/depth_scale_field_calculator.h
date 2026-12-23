#ifndef CORE_GEOMETRY_SPATIAL_MAP_DEPTH_SCALE_FIELD_CALCULATOR_H_
#define CORE_GEOMETRY_SPATIAL_MAP_DEPTH_SCALE_FIELD_CALCULATOR_H_

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"
#include "wrapped_external/eigen_sparse_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class DepthScaleFieldCalculator {
 public:
  static std::optional<Eigen::MatrixXf> Run(const Eigen::MatrixXf& depth,
                                            const domain::frame::PinholeCamera& camera,
                                            const Eigen::MatrixXf& points);

  static constexpr std::size_t kMinAnchorCount_ = 30;

 private:
  static constexpr std::size_t kCornerCount_ = 4;
  static constexpr double kNodeSpacingPixels_ = 12.5;
  static constexpr double kPixelCenter_ = 0.5;
  static constexpr int kMinNodesPerSide_ = 2;
  static constexpr double kSmoothness_ = 0.003;
  static constexpr double kDamping_ = 0.0003;
  static constexpr double kRidge_ = 1e-6;
  static constexpr int kRobustRoundCount_ = 3;
  static constexpr double kRobustSpreads_ = 1.5;
  static constexpr double kMinRobustSpread_ = 1e-4;
  static constexpr double kVisibleLogTolerance_ = 0.15;
  static constexpr int kVisibleRoundCount_ = 3;
  static constexpr std::array<double, 3> kCurvatureStencil_ = {1.0, -2.0, 1.0};
  static constexpr std::array<double, 2> kSlopeStencil_ = {1.0, -1.0};

  struct Anchor {
    int row = 0;
    int column = 0;
    double log_ratio = 0.0;
  };
  struct NodeGrid {
    int height = 0;
    int width = 0;
  };
  struct Corners {
    std::array<int, kCornerCount_> nodes = {};
    std::array<double, kCornerCount_> weights = {};
  };

  static bool IsValidInput(const Eigen::MatrixXf& depth, const domain::frame::PinholeCamera& camera,
                           const Eigen::MatrixXf& points);
  static std::vector<Anchor> ProjectPoints(const Eigen::MatrixXf& depth,
                                           const domain::frame::PinholeCamera& camera,
                                           const Eigen::MatrixXf& points);
  static std::vector<Anchor> SelectVisibleAnchors(const std::vector<Anchor>& anchors);
  static double CalculateMedianLogRatio(const std::vector<Anchor>& anchors);
  static NodeGrid CalculateNodeGrid(const Eigen::MatrixXf& depth);
  static std::vector<Corners> CalculateAnchorCorners(const std::vector<Anchor>& anchors,
                                                     const Eigen::MatrixXf& depth,
                                                     const NodeGrid& grid);
  static Corners CalculateCorners(double row_center, double column_center, int height, int width,
                                  const NodeGrid& grid);
  static std::optional<Eigen::VectorXd> SolveField(const std::vector<Anchor>& anchors,
                                                   const std::vector<Corners>& corners,
                                                   const NodeGrid& grid, double center);
  static std::vector<Eigen::Triplet<double>> CalculateRegularTerms(const NodeGrid& grid,
                                                                   double anchor_count);
  static void AddDifferenceTerms(int first_node, int stride, std::span<const double> stencil,
                                 double weight, std::vector<Eigen::Triplet<double>>* terms);
  static std::optional<Eigen::VectorXd> SolveWeightedField(
      const std::vector<Anchor>& anchors, const std::vector<Corners>& corners,
      const std::vector<Eigen::Triplet<double>>& regular_terms,
      const std::vector<double>& robust_weights, int node_count, double center);
  static std::vector<double> CalculateResiduals(const std::vector<Anchor>& anchors,
                                                const std::vector<Corners>& corners,
                                                const Eigen::VectorXd& field, double center);
  static std::vector<double> CalculateRobustWeights(const std::vector<double>& residuals);
  static double CalculateLogScale(const Corners& corners, const Eigen::VectorXd& field,
                                  double center);
  static Eigen::MatrixXf CalculateFittedDepth(const Eigen::MatrixXf& depth,
                                              const Eigen::VectorXd& field, const NodeGrid& grid,
                                              double center);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPATIAL_MAP_DEPTH_SCALE_FIELD_CALCULATOR_H_
