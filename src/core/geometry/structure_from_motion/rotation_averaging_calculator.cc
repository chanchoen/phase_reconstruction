#include "core/geometry/structure_from_motion/rotation_averaging_calculator.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>
#include <queue>
#include <utility>

#include "core/geometry/clustering/disjoint_set_calculator.h"

namespace phase::core::geometry {

std::vector<Eigen::Matrix3d> RotationAveragingCalculator::Run(
    const domain::sfm::ViewGraph& graph, const std::vector<std::uint8_t>& is_valid_pair,
    const std::vector<std::uint8_t>& is_registered) {
  const std::size_t image_count = graph.images().size();
  const std::vector<Edge> edges = CollectEdges(graph, is_valid_pair, is_registered);
  const std::size_t root = static_cast<std::size_t>(
      std::find(is_registered.begin(), is_registered.end(), 1) - is_registered.begin());
  if (edges.empty() || root >= image_count) {
    return std::vector<Eigen::Matrix3d>(image_count, Eigen::Matrix3d::Identity());
  }
  std::vector<Eigen::Matrix3d> rotations = InitializeWithSpanningTree(edges, image_count, root);
  RefineWithLeastAbsoluteDeviations(edges, is_registered, root, &rotations);
  RefineWithReweightedLeastSquares(edges, is_registered, root, &rotations);
  return rotations;
}

std::vector<RotationAveragingCalculator::Edge> RotationAveragingCalculator::CollectEdges(
    const domain::sfm::ViewGraph& graph, const std::vector<std::uint8_t>& is_valid_pair,
    const std::vector<std::uint8_t>& is_registered) {
  std::vector<Edge> edges;
  for (std::size_t pair_index = 0; pair_index < graph.pairs().size(); ++pair_index) {
    const domain::sfm::ViewGraphPair& pair = graph.pairs()[pair_index];
    if (is_valid_pair[pair_index] == 0 || is_registered[pair.first_image()] == 0 ||
        is_registered[pair.second_image()] == 0) {
      continue;
    }
    Edge edge;
    edge.first = pair.first_image();
    edge.second = pair.second_image();
    edge.rotation = pair.rotation_second_from_first();
    edge.weight = static_cast<double>(pair.MatchCount());
    edges.push_back(edge);
  }
  return edges;
}

std::vector<Eigen::Matrix3d> RotationAveragingCalculator::InitializeWithSpanningTree(
    const std::vector<Edge>& edges, std::size_t image_count, std::size_t root) {
  std::vector<std::vector<std::size_t>> tree_edges_of_image(image_count);
  for (const std::size_t edge : SelectSpanningTree(edges, image_count)) {
    tree_edges_of_image[edges[edge].first].push_back(edge);
    tree_edges_of_image[edges[edge].second].push_back(edge);
  }
  std::vector<Eigen::Matrix3d> rotations(image_count, Eigen::Matrix3d::Identity());
  std::vector<std::uint8_t> is_visited(image_count, 0);
  std::queue<std::size_t> pending;
  pending.push(root);
  is_visited[root] = 1;
  while (!pending.empty()) {
    const std::size_t parent = pending.front();
    pending.pop();
    for (const std::size_t edge_index : tree_edges_of_image[parent]) {
      const Edge& edge = edges[edge_index];
      const std::size_t child = edge.first == parent ? edge.second : edge.first;
      if (is_visited[child] != 0) {
        continue;
      }
      const Eigen::Matrix3d relative =
          edge.second == child ? edge.rotation : Eigen::Matrix3d(edge.rotation.transpose());
      rotations[child] = relative * rotations[parent];
      is_visited[child] = 1;
      pending.push(child);
    }
  }
  return rotations;
}

std::vector<std::size_t> RotationAveragingCalculator::SelectSpanningTree(
    const std::vector<Edge>& edges, std::size_t image_count) {
  std::vector<std::size_t> order(edges.size());
  std::iota(order.begin(), order.end(), std::size_t{0});
  std::stable_sort(order.begin(), order.end(), [&edges](std::size_t first, std::size_t second) {
    return edges[first].weight > edges[second].weight;
  });
  DisjointSetCalculator::Pairs ordered_pairs(static_cast<Eigen::Index>(order.size()), 2);
  for (std::size_t rank = 0; rank < order.size(); ++rank) {
    ordered_pairs(static_cast<Eigen::Index>(rank), 0) =
        static_cast<std::uint32_t>(edges[order[rank]].first);
    ordered_pairs(static_cast<Eigen::Index>(rank), 1) =
        static_cast<std::uint32_t>(edges[order[rank]].second);
  }
  const DisjointSets sets = DisjointSetCalculator::Run(image_count, ordered_pairs);
  std::vector<std::size_t> tree;
  for (std::size_t rank = 0; rank < order.size(); ++rank) {
    if (sets.is_joining()[rank] != 0) {
      tree.push_back(order[rank]);
    }
  }
  return tree;
}

void RotationAveragingCalculator::RefineWithLeastAbsoluteDeviations(
    const std::vector<Edge>& edges, const std::vector<std::uint8_t>& is_registered,
    std::size_t root, std::vector<Eigen::Matrix3d>* rotations) {
  const Eigen::LLT<Eigen::MatrixXd> laplacian(CalculateLaplacian(
      edges, Eigen::VectorXd::Ones(static_cast<Eigen::Index>(edges.size())), is_registered, root));
  std::size_t inner_iteration_count = kFirstInnerIterationCount_;
  for (std::size_t iteration = 0; iteration < kMaxLeastAbsoluteIterationCount_; ++iteration) {
    const Rows steps = SolveLeastAbsoluteDeviations(
        edges, laplacian, CalculateResiduals(edges, *rotations), inner_iteration_count);
    if (ApplySteps(steps, is_registered, rotations) < kStepConvergenceRadians_) {
      break;
    }
    inner_iteration_count =
        std::min(kInnerIterationGrowth_ * inner_iteration_count, kMaxInnerIterationCount_);
  }
}

RotationAveragingCalculator::Rows RotationAveragingCalculator::SolveLeastAbsoluteDeviations(
    const std::vector<Edge>& edges, const Eigen::LLT<Eigen::MatrixXd>& laplacian,
    const Rows& residuals, std::size_t max_iteration_count) {
  const std::size_t image_count = static_cast<std::size_t>(laplacian.rows());
  const double value_count = static_cast<double>(residuals.size());
  Rows steps = Rows::Zero(static_cast<Eigen::Index>(image_count), 3);
  Rows slack = Rows::Zero(residuals.rows(), 3);
  Rows dual = Rows::Zero(residuals.rows(), 3);
  for (std::size_t iteration = 0; iteration < max_iteration_count; ++iteration) {
    steps = laplacian.solve(CalculateImageSums(edges, residuals + slack - dual, image_count));
    const Rows predicted = CalculateEdgeDifferences(edges, steps);
    const Rows shifted = predicted - residuals + dual;
    const Rows next_slack = (shifted.array().abs() - kShrinkage_).max(0.0) * shifted.array().sign();
    const Rows primal = predicted - residuals - next_slack;
    const Rows dual_change = CalculateImageSums(edges, next_slack - slack, image_count);
    dual += primal;
    slack = next_slack;
    const double primal_tolerance =
        std::sqrt(value_count) * kAbsoluteTolerance_ +
        kRelativeTolerance_ * std::max({predicted.norm(), slack.norm(), residuals.norm()});
    const double dual_tolerance =
        std::sqrt(static_cast<double>(steps.size())) * kAbsoluteTolerance_ +
        kRelativeTolerance_ * CalculateImageSums(edges, dual, image_count).norm();
    if (primal.norm() < primal_tolerance && dual_change.norm() < dual_tolerance) {
      break;
    }
  }
  return steps;
}

void RotationAveragingCalculator::RefineWithReweightedLeastSquares(
    const std::vector<Edge>& edges, const std::vector<std::uint8_t>& is_registered,
    std::size_t root, std::vector<Eigen::Matrix3d>* rotations) {
  const double sigma = kLossSigmaDegrees_ * std::numbers::pi / 180.0;
  const double squared_sigma = sigma * sigma;
  const std::size_t image_count = rotations->size();
  for (std::size_t iteration = 0; iteration < kMaxReweightedIterationCount_; ++iteration) {
    const Rows residuals = CalculateResiduals(edges, *rotations);
    Eigen::VectorXd weights(residuals.rows());
    for (Eigen::Index edge = 0; edge < residuals.rows(); ++edge) {
      const double spread = residuals.row(edge).squaredNorm() + squared_sigma;
      weights(edge) = squared_sigma / (spread * spread);
    }
    const Eigen::LLT<Eigen::MatrixXd> laplacian(
        CalculateLaplacian(edges, weights, is_registered, root));
    const Rows steps =
        laplacian.solve(CalculateImageSums(edges, weights.asDiagonal() * residuals, image_count));
    if (!steps.allFinite() ||
        ApplySteps(steps, is_registered, rotations) < kStepConvergenceRadians_) {
      break;
    }
  }
}

Eigen::MatrixXd RotationAveragingCalculator::CalculateLaplacian(
    const std::vector<Edge>& edges, const Eigen::VectorXd& weights,
    const std::vector<std::uint8_t>& is_registered, std::size_t root) {
  const Eigen::Index image_count = static_cast<Eigen::Index>(is_registered.size());
  Eigen::MatrixXd laplacian = Eigen::MatrixXd::Zero(image_count, image_count);
  for (std::size_t edge = 0; edge < edges.size(); ++edge) {
    const Eigen::Index first = static_cast<Eigen::Index>(edges[edge].first);
    const Eigen::Index second = static_cast<Eigen::Index>(edges[edge].second);
    const double weight = weights(static_cast<Eigen::Index>(edge));
    laplacian(first, first) += weight;
    laplacian(second, second) += weight;
    laplacian(first, second) -= weight;
    laplacian(second, first) -= weight;
  }
  for (Eigen::Index image = 0; image < image_count; ++image) {
    if (is_registered[static_cast<std::size_t>(image)] == 0) {
      laplacian(image, image) = 1.0;
    }
  }
  laplacian(static_cast<Eigen::Index>(root), static_cast<Eigen::Index>(root)) += weights.maxCoeff();
  return laplacian;
}

RotationAveragingCalculator::Rows RotationAveragingCalculator::CalculateResiduals(
    const std::vector<Edge>& edges, const std::vector<Eigen::Matrix3d>& rotations) {
  Rows residuals(static_cast<Eigen::Index>(edges.size()), 3);
  for (std::size_t edge = 0; edge < edges.size(); ++edge) {
    const Eigen::AngleAxisd error(rotations[edges[edge].second].transpose() * edges[edge].rotation *
                                  rotations[edges[edge].first]);
    residuals.row(static_cast<Eigen::Index>(edge)) = (error.angle() * error.axis()).transpose();
  }
  return residuals;
}

RotationAveragingCalculator::Rows RotationAveragingCalculator::CalculateEdgeDifferences(
    const std::vector<Edge>& edges, const Rows& steps) {
  Rows differences(static_cast<Eigen::Index>(edges.size()), 3);
  for (std::size_t edge = 0; edge < edges.size(); ++edge) {
    differences.row(static_cast<Eigen::Index>(edge)) =
        steps.row(static_cast<Eigen::Index>(edges[edge].second)) -
        steps.row(static_cast<Eigen::Index>(edges[edge].first));
  }
  return differences;
}

RotationAveragingCalculator::Rows RotationAveragingCalculator::CalculateImageSums(
    const std::vector<Edge>& edges, const Rows& values, std::size_t image_count) {
  Rows sums = Rows::Zero(static_cast<Eigen::Index>(image_count), 3);
  for (std::size_t edge = 0; edge < edges.size(); ++edge) {
    sums.row(static_cast<Eigen::Index>(edges[edge].second)) +=
        values.row(static_cast<Eigen::Index>(edge));
    sums.row(static_cast<Eigen::Index>(edges[edge].first)) -=
        values.row(static_cast<Eigen::Index>(edge));
  }
  return sums;
}

double RotationAveragingCalculator::ApplySteps(const Rows& steps,
                                               const std::vector<std::uint8_t>& is_registered,
                                               std::vector<Eigen::Matrix3d>* rotations) {
  double step_sum = 0.0;
  std::size_t registered_count = 0;
  for (std::size_t image = 0; image < rotations->size(); ++image) {
    if (is_registered[image] == 0) {
      continue;
    }
    const Eigen::Vector3d step = steps.row(static_cast<Eigen::Index>(image)).transpose();
    const double angle = step.norm();
    if (angle > 0.0) {
      (*rotations)[image] = (*rotations)[image] * Eigen::AngleAxisd(angle, step / angle);
    }
    step_sum += angle;
    ++registered_count;
  }
  return registered_count == 0 ? 0.0 : step_sum / static_cast<double>(registered_count);
}

}  // namespace phase::core::geometry
