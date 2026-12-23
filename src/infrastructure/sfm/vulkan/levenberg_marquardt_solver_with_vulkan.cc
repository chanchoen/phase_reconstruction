#include "infrastructure/sfm/vulkan/levenberg_marquardt_solver_with_vulkan.h"

#include <algorithm>
#include <cmath>

namespace phase::infrastructure::sfm {

double LevenbergMarquardtOptions::initial_radius() const {
  return initial_radius_;
}

void LevenbergMarquardtOptions::set_initial_radius(double initial_radius) {
  initial_radius_ = initial_radius;
}

double LevenbergMarquardtOptions::max_radius() const {
  return max_radius_;
}

void LevenbergMarquardtOptions::set_max_radius(double max_radius) {
  max_radius_ = max_radius;
}

std::size_t LevenbergMarquardtOptions::max_iteration_count() const {
  return max_iteration_count_;
}

void LevenbergMarquardtOptions::set_max_iteration_count(std::size_t max_iteration_count) {
  max_iteration_count_ = max_iteration_count;
}

double LevenbergMarquardtOptions::huber_scale() const {
  return huber_scale_;
}

void LevenbergMarquardtOptions::set_huber_scale(double huber_scale) {
  huber_scale_ = huber_scale;
}

double LevenbergMarquardtOptions::cost_window_tolerance() const {
  return cost_window_tolerance_;
}

void LevenbergMarquardtOptions::set_cost_window_tolerance(double cost_window_tolerance) {
  cost_window_tolerance_ = cost_window_tolerance;
}

domain::sfm::OptimizedReconstruction LevenbergMarquardtSolverWithVulkan::Run(
    StructureFromMotionDevice& device, const VulkanLeastSquaresKernelSet& kernels,
    LeastSquaresState& state, const domain::sfm::SfmReconstruction& reconstruction,
    const LevenbergMarquardtOptions& options, std::stop_token stop_token) {
  domain::sfm::OptimizedReconstruction optimized;
  optimized.reconstruction() = reconstruction;
  if (state.topology().ObservationCount() == 0) {
    return optimized;
  }
  SchurComplementPassWithVulkan pass(device.Acquire(), kernels);
  pass.SetTopology(state.topology());
  Minimize(pass, state, options, stop_token, &optimized);
  state.Write(&optimized.reconstruction());
  return optimized;
}

void LevenbergMarquardtSolverWithVulkan::Minimize(SchurComplementPassWithVulkan& pass,
                                                  LeastSquaresState& state,
                                                  const LevenbergMarquardtOptions& options,
                                                  std::stop_token stop_token,
                                                  domain::sfm::OptimizedReconstruction* optimized) {
  const float huber_scale = static_cast<float>(options.huber_scale());
  state.Upload(pass);
  pass.Linearize(huber_scale);
  double cost = state.Cost();
  optimized->set_initial_cost(cost);
  std::vector<double> costs = {cost};
  TrustRegion region;
  region.radius = options.initial_radius();
  region.radius_decrease = kFirstRadiusDecrease_;
  std::size_t rejection_count = 0;
  while (optimized->iteration_count() < options.max_iteration_count()) {
    if (stop_token.stop_requested()) {
      optimized->set_is_stopped(true);
      break;
    }
    const double damping = 1.0 / region.radius;
    const LinearSystem system = CalculateLinearSystem(pass, damping);
    const LinearSolution solution = Solve(pass, system);
    optimized->set_linear_iteration_count(optimized->linear_iteration_count() +
                                          solution.iteration_count);
    const SchurBackSubstitution points = pass.BackSubstitute(solution.step, system.damping);
    const double predicted_decrease = CalculatePredictedDecrease(system, solution.step, points);
    state.Move(solution.step, points.point_steps(), damping);
    const double candidate_cost = state.Cost();
    optimized->set_iteration_count(optimized->iteration_count() + 1);
    if (!(candidate_cost <= cost)) {
      state.Revert();
      ++rejection_count;
      if (rejection_count >= kMaxRejectionCount_) {
        break;
      }
      ShrinkRadius(&region);
      continue;
    }
    state.Upload(pass);
    pass.Linearize(huber_scale);
    rejection_count = 0;
    UpdateRadius((cost - candidate_cost) / predicted_decrease, options.max_radius(), &region);
    const bool is_unchanged = candidate_cost == cost;
    cost = candidate_cost;
    costs.push_back(cost);
    if (is_unchanged || HasConverged(costs, options.cost_window_tolerance())) {
      break;
    }
  }
  optimized->set_final_cost(cost);
}

LevenbergMarquardtSolverWithVulkan::LinearSystem
LevenbergMarquardtSolverWithVulkan::CalculateLinearSystem(SchurComplementPassWithVulkan& pass,
                                                          double damping) {
  LinearSystem system;
  system.damping = static_cast<float>(damping);
  system.blocks = pass.CalculateBlocks(system.damping);
  const Eigen::VectorXd& diagonal = system.blocks.diagonal();
  system.extra_diagonal = diagonal.cwiseMax(kMinDiagonal_) * (1.0 + damping) - diagonal;
  system.preconditioners.reserve(system.blocks.blocks().size());
  Eigen::Index offset = 0;
  for (const auto& block : system.blocks.blocks()) {
    Eigen::MatrixXd damped = block;
    damped.diagonal() += system.extra_diagonal.segment(offset, block.rows());
    system.preconditioners.push_back(damped.inverse());
    offset += block.rows();
  }
  return system;
}

LevenbergMarquardtSolverWithVulkan::LinearSolution LevenbergMarquardtSolverWithVulkan::Solve(
    SchurComplementPassWithVulkan& pass, const LinearSystem& system) {
  const Eigen::VectorXd& right_hand_side = system.blocks.right_hand_side();
  LinearSolution solution;
  solution.step = Eigen::VectorXd::Zero(right_hand_side.size());
  Eigen::VectorXd residual = right_hand_side;
  Eigen::VectorXd preconditioned = ApplyPreconditioner(system, residual);
  Eigen::VectorXd direction = preconditioned;
  double residual_dot = residual.dot(preconditioned);
  const double target = kLinearTolerance_ * right_hand_side.norm();
  while (solution.iteration_count < kMaxLinearIterationCount_ && residual.norm() > target) {
    const Eigen::VectorXd product = pass.ApplySchurComplement(direction, system.damping) +
                                    system.extra_diagonal.cwiseProduct(direction);
    const double curvature = direction.dot(product);
    if (!(curvature > 0.0)) {
      break;
    }
    const double alpha = residual_dot / curvature;
    solution.step += alpha * direction;
    residual -= alpha * product;
    preconditioned = ApplyPreconditioner(system, residual);
    const double next_dot = residual.dot(preconditioned);
    direction = preconditioned + (next_dot / residual_dot) * direction;
    residual_dot = next_dot;
    ++solution.iteration_count;
  }
  return solution;
}

Eigen::VectorXd LevenbergMarquardtSolverWithVulkan::ApplyPreconditioner(
    const LinearSystem& system, const Eigen::VectorXd& input) {
  Eigen::VectorXd output(input.size());
  Eigen::Index offset = 0;
  for (const auto& preconditioner : system.preconditioners) {
    output.segment(offset, preconditioner.rows()).noalias() =
        preconditioner * input.segment(offset, preconditioner.rows());
    offset += preconditioner.rows();
  }
  return output;
}

double LevenbergMarquardtSolverWithVulkan::CalculatePredictedDecrease(
    const LinearSystem& system, const Eigen::VectorXd& step, const SchurBackSubstitution& points) {
  return points.predicted_decrease() + step.dot(system.extra_diagonal.cwiseProduct(step)) -
         system.blocks.gradient().dot(step);
}

void LevenbergMarquardtSolverWithVulkan::UpdateRadius(double quality, double max_radius,
                                                      TrustRegion* region) {
  if (quality > kGoodStepQuality_) {
    region->radius = std::min(kRadiusGrowth_ * region->radius, max_radius);
    region->radius_decrease = kFirstRadiusDecrease_;
  } else if (quality > kPoorStepQuality_) {
    region->radius_decrease = kFirstRadiusDecrease_;
  } else {
    ShrinkRadius(region);
  }
}

void LevenbergMarquardtSolverWithVulkan::ShrinkRadius(TrustRegion* region) {
  region->radius = std::max(region->radius * region->radius_decrease, kMinRadius_);
  region->radius_decrease *= kRadiusDecreaseShrink_;
}

bool LevenbergMarquardtSolverWithVulkan::HasConverged(const std::vector<double>& costs,
                                                      double tolerance) {
  if (costs.size() < 2 * kCostWindow_) {
    return false;
  }
  double previous = 0.0;
  double latest = 0.0;
  for (std::size_t index = 0; index < kCostWindow_; ++index) {
    latest += costs[costs.size() - 1 - index];
    previous += costs[costs.size() - 1 - kCostWindow_ - index];
  }
  return std::abs(previous - latest) < tolerance * previous;
}

}  // namespace phase::infrastructure::sfm
