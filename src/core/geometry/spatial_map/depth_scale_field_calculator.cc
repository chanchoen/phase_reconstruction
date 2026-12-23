#include "core/geometry/spatial_map/depth_scale_field_calculator.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/geometry/projection/camera_point_projector.h"
#include "core/geometry/statistics/median_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::MatrixXf> DepthScaleFieldCalculator::Run(
    const Eigen::MatrixXf& depth, const domain::frame::PinholeCamera& camera,
    const Eigen::MatrixXf& points) {
  if (!IsValidInput(depth, camera, points)) {
    return std::nullopt;
  }
  const std::vector<Anchor> anchors = SelectVisibleAnchors(ProjectPoints(depth, camera, points));
  if (anchors.size() < kMinAnchorCount_) {
    return std::nullopt;
  }
  const NodeGrid grid = CalculateNodeGrid(depth);
  const double center = CalculateMedianLogRatio(anchors);
  const std::optional<Eigen::VectorXd> field =
      SolveField(anchors, CalculateAnchorCorners(anchors, depth, grid), grid, center);
  if (!field.has_value()) {
    return std::nullopt;
  }
  return CalculateFittedDepth(depth, *field, grid, center);
}

bool DepthScaleFieldCalculator::IsValidInput(const Eigen::MatrixXf& depth,
                                             const domain::frame::PinholeCamera& camera,
                                             const Eigen::MatrixXf& points) {
  return depth.size() > 0 && camera.width() == depth.cols() && camera.height() == depth.rows() &&
         (points.rows() == 0 || points.cols() == 3);
}

std::vector<DepthScaleFieldCalculator::Anchor> DepthScaleFieldCalculator::ProjectPoints(
    const Eigen::MatrixXf& depth, const domain::frame::PinholeCamera& camera,
    const Eigen::MatrixXf& points) {
  const float width = static_cast<float>(depth.cols());
  const float height = static_cast<float>(depth.rows());
  std::vector<Anchor> anchors;
  for (Eigen::Index point_index = 0; point_index < points.rows(); ++point_index) {
    const CameraPointProjection projection =
        CameraPointProjector::Run(points.row(point_index).transpose(), camera);
    if (!projection.is_in_front()) {
      continue;
    }
    const Eigen::Vector3f& local = projection.point_camera();
    const float x = projection.pixel().x();
    const float y = projection.pixel().y();
    if (!(x >= 0.0f && x < width && y >= 0.0f && y < height)) {
      continue;
    }
    Anchor anchor;
    anchor.row = static_cast<int>(y);
    anchor.column = static_cast<int>(x);
    const float estimated = depth(anchor.row, anchor.column);
    if (!(estimated > 0.0f) || !std::isfinite(estimated)) {
      continue;
    }
    anchor.log_ratio = std::log(static_cast<double>(local.z()) / static_cast<double>(estimated));
    anchors.push_back(anchor);
  }
  return anchors;
}

std::vector<DepthScaleFieldCalculator::Anchor> DepthScaleFieldCalculator::SelectVisibleAnchors(
    const std::vector<Anchor>& anchors) {
  if (anchors.size() < kMinAnchorCount_) {
    return anchors;
  }
  double center = CalculateMedianLogRatio(anchors);
  std::vector<Anchor> visible = anchors;
  for (int round = 0; round < kVisibleRoundCount_; ++round) {
    visible.clear();
    for (const Anchor& anchor : anchors) {
      if (std::abs(anchor.log_ratio - center) < kVisibleLogTolerance_) {
        visible.push_back(anchor);
      }
    }
    if (visible.size() < kMinAnchorCount_) {
      break;
    }
    center = CalculateMedianLogRatio(visible);
  }
  return visible;
}

double DepthScaleFieldCalculator::CalculateMedianLogRatio(const std::vector<Anchor>& anchors) {
  std::vector<float> ratios;
  ratios.reserve(anchors.size());
  for (const Anchor& anchor : anchors) {
    ratios.push_back(static_cast<float>(anchor.log_ratio));
  }
  return static_cast<double>(MedianCalculator::Run(std::move(ratios)));
}

DepthScaleFieldCalculator::NodeGrid DepthScaleFieldCalculator::CalculateNodeGrid(
    const Eigen::MatrixXf& depth) {
  NodeGrid grid;
  grid.height = std::max(
      static_cast<int>(std::lround(static_cast<double>(depth.rows()) / kNodeSpacingPixels_)) + 1,
      kMinNodesPerSide_);
  grid.width = std::max(
      static_cast<int>(std::lround(static_cast<double>(depth.cols()) / kNodeSpacingPixels_)) + 1,
      kMinNodesPerSide_);
  return grid;
}

std::vector<DepthScaleFieldCalculator::Corners> DepthScaleFieldCalculator::CalculateAnchorCorners(
    const std::vector<Anchor>& anchors, const Eigen::MatrixXf& depth, const NodeGrid& grid) {
  const int height = static_cast<int>(depth.rows());
  const int width = static_cast<int>(depth.cols());
  std::vector<Corners> corners;
  corners.reserve(anchors.size());
  for (const Anchor& anchor : anchors) {
    corners.push_back(CalculateCorners(anchor.row + kPixelCenter_, anchor.column + kPixelCenter_,
                                       height, width, grid));
  }
  return corners;
}

DepthScaleFieldCalculator::Corners DepthScaleFieldCalculator::CalculateCorners(
    double row_center, double column_center, int height, int width, const NodeGrid& grid) {
  const double grid_row = row_center / height * (grid.height - 1);
  const double grid_column = column_center / width * (grid.width - 1);
  const int top =
      std::clamp(static_cast<int>(std::floor(grid_row)), 0, grid.height - kMinNodesPerSide_);
  const int left =
      std::clamp(static_cast<int>(std::floor(grid_column)), 0, grid.width - kMinNodesPerSide_);
  const double row_share = grid_row - top;
  const double column_share = grid_column - left;
  const int first = top * grid.width + left;
  Corners corners;
  corners.nodes = {first, first + 1, first + grid.width, first + grid.width + 1};
  corners.weights = {(1.0 - row_share) * (1.0 - column_share), (1.0 - row_share) * column_share,
                     row_share * (1.0 - column_share), row_share * column_share};
  return corners;
}

std::optional<Eigen::VectorXd> DepthScaleFieldCalculator::SolveField(
    const std::vector<Anchor>& anchors, const std::vector<Corners>& corners, const NodeGrid& grid,
    double center) {
  const int node_count = grid.height * grid.width;
  const std::vector<Eigen::Triplet<double>> regular_terms =
      CalculateRegularTerms(grid, static_cast<double>(anchors.size()));
  std::vector<double> robust_weights(anchors.size(), 1.0);
  Eigen::VectorXd field = Eigen::VectorXd::Zero(node_count);
  for (int round = 0; round < kRobustRoundCount_; ++round) {
    std::optional<Eigen::VectorXd> solved =
        SolveWeightedField(anchors, corners, regular_terms, robust_weights, node_count, center);
    if (!solved.has_value()) {
      return std::nullopt;
    }
    field = std::move(*solved);
    robust_weights = CalculateRobustWeights(CalculateResiduals(anchors, corners, field, center));
  }
  return field;
}

std::vector<Eigen::Triplet<double>> DepthScaleFieldCalculator::CalculateRegularTerms(
    const NodeGrid& grid, double anchor_count) {
  const double smoothness = kSmoothness_ * anchor_count;
  const double damping = kDamping_ * anchor_count;
  const int curvature_reach = static_cast<int>(kCurvatureStencil_.size()) - 1;
  const int slope_reach = static_cast<int>(kSlopeStencil_.size()) - 1;
  std::vector<Eigen::Triplet<double>> terms;
  for (int row = 0; row < grid.height; ++row) {
    for (int column = 0; column < grid.width; ++column) {
      const int node = row * grid.width + column;
      terms.emplace_back(node, node, kRidge_ * anchor_count);
      if (row + curvature_reach < grid.height) {
        AddDifferenceTerms(node, grid.width, kCurvatureStencil_, smoothness, &terms);
      }
      if (column + curvature_reach < grid.width) {
        AddDifferenceTerms(node, 1, kCurvatureStencil_, smoothness, &terms);
      }
      if (row + slope_reach < grid.height) {
        AddDifferenceTerms(node, grid.width, kSlopeStencil_, damping, &terms);
      }
      if (column + slope_reach < grid.width) {
        AddDifferenceTerms(node, 1, kSlopeStencil_, damping, &terms);
      }
    }
  }
  return terms;
}

void DepthScaleFieldCalculator::AddDifferenceTerms(int first_node, int stride,
                                                   std::span<const double> stencil, double weight,
                                                   std::vector<Eigen::Triplet<double>>* terms) {
  for (std::size_t tap = 0; tap < stencil.size(); ++tap) {
    for (std::size_t other_tap = 0; other_tap < stencil.size(); ++other_tap) {
      terms->emplace_back(first_node + stride * static_cast<int>(tap),
                          first_node + stride * static_cast<int>(other_tap),
                          weight * stencil[tap] * stencil[other_tap]);
    }
  }
}

std::optional<Eigen::VectorXd> DepthScaleFieldCalculator::SolveWeightedField(
    const std::vector<Anchor>& anchors, const std::vector<Corners>& corners,
    const std::vector<Eigen::Triplet<double>>& regular_terms,
    const std::vector<double>& robust_weights, int node_count, double center) {
  std::vector<Eigen::Triplet<double>> terms = regular_terms;
  Eigen::VectorXd right = Eigen::VectorXd::Zero(node_count);
  for (std::size_t anchor_index = 0; anchor_index < anchors.size(); ++anchor_index) {
    const Corners& corner = corners[anchor_index];
    const double weight = robust_weights[anchor_index];
    for (std::size_t slot = 0; slot < kCornerCount_; ++slot) {
      for (std::size_t other_slot = 0; other_slot < kCornerCount_; ++other_slot) {
        terms.emplace_back(corner.nodes[slot], corner.nodes[other_slot],
                           weight * corner.weights[slot] * corner.weights[other_slot]);
      }
      right(corner.nodes[slot]) +=
          weight * corner.weights[slot] * (anchors[anchor_index].log_ratio - center);
    }
  }
  Eigen::SparseMatrix<double> normal(node_count, node_count);
  normal.setFromTriplets(terms.begin(), terms.end());
  const Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> solver(normal);
  if (solver.info() != Eigen::Success) {
    return std::nullopt;
  }
  return Eigen::VectorXd(solver.solve(right));
}

std::vector<double> DepthScaleFieldCalculator::CalculateResiduals(
    const std::vector<Anchor>& anchors, const std::vector<Corners>& corners,
    const Eigen::VectorXd& field, double center) {
  std::vector<double> residuals(anchors.size(), 0.0);
  for (std::size_t anchor_index = 0; anchor_index < anchors.size(); ++anchor_index) {
    residuals[anchor_index] = std::abs(CalculateLogScale(corners[anchor_index], field, center) -
                                       anchors[anchor_index].log_ratio);
  }
  return residuals;
}

std::vector<double> DepthScaleFieldCalculator::CalculateRobustWeights(
    const std::vector<double>& residuals) {
  std::vector<float> spread(residuals.size(), 0.0f);
  for (std::size_t anchor_index = 0; anchor_index < residuals.size(); ++anchor_index) {
    spread[anchor_index] = static_cast<float>(residuals[anchor_index]);
  }
  const double limit =
      kRobustSpreads_ *
      std::max(static_cast<double>(MedianCalculator::Run(std::move(spread))), kMinRobustSpread_);
  std::vector<double> weights(residuals.size(), 1.0);
  for (std::size_t anchor_index = 0; anchor_index < residuals.size(); ++anchor_index) {
    if (residuals[anchor_index] > limit) {
      weights[anchor_index] = limit / residuals[anchor_index];
    }
  }
  return weights;
}

double DepthScaleFieldCalculator::CalculateLogScale(const Corners& corners,
                                                    const Eigen::VectorXd& field, double center) {
  double log_scale = center;
  for (std::size_t slot = 0; slot < kCornerCount_; ++slot) {
    log_scale += corners.weights[slot] * field(corners.nodes[slot]);
  }
  return log_scale;
}

Eigen::MatrixXf DepthScaleFieldCalculator::CalculateFittedDepth(const Eigen::MatrixXf& depth,
                                                                const Eigen::VectorXd& field,
                                                                const NodeGrid& grid,
                                                                double center) {
  const int height = static_cast<int>(depth.rows());
  const int width = static_cast<int>(depth.cols());
  Eigen::MatrixXf fitted = Eigen::MatrixXf::Zero(height, width);
  for (int column = 0; column < width; ++column) {
    for (int row = 0; row < height; ++row) {
      const float estimated = depth(row, column);
      if (!(estimated > 0.0f) || !std::isfinite(estimated)) {
        continue;
      }
      const double log_scale = CalculateLogScale(
          CalculateCorners(row + kPixelCenter_, column + kPixelCenter_, height, width, grid), field,
          center);
      fitted(row, column) = estimated * static_cast<float>(std::exp(log_scale));
    }
  }
  return fitted;
}

}  // namespace phase::core::geometry
