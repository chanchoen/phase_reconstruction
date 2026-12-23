#include "test_support/cpu_reference/bundle_adjustment_solver_with_cpu_reference.h"

#include "test_support/cpu_reference/bundle_adjustment_problem.h"

namespace phase::infrastructure::sfm {

BundleAdjustmentSolverWithCpuReference::BundleAdjustmentSolverWithCpuReference(
    const SparseLeastSquaresOptions& options, double huber_scale)
    : options_(options), huber_scale_(huber_scale) {}

domain::sfm::OptimizedReconstruction BundleAdjustmentSolverWithCpuReference::Run(
    const domain::sfm::SfmReconstruction& reconstruction, std::stop_token stop_token) {
  BundleAdjustmentProblem<double> problem(reconstruction, huber_scale_);
  summary_ = SparseLeastSquaresSolver<BundleAdjustmentProblem<double>>::Run(&problem, options_,
                                                                            stop_token);
  domain::sfm::OptimizedReconstruction optimized;
  optimized.reconstruction() = reconstruction;
  problem.Write(&optimized.reconstruction());
  optimized.set_iteration_count(summary_.iteration_count);
  optimized.set_linear_iteration_count(summary_.linear_iteration_count);
  optimized.set_initial_cost(summary_.initial_cost);
  optimized.set_final_cost(summary_.final_cost);
  optimized.set_is_stopped(summary_.is_stopped);
  return optimized;
}

const SparseLeastSquaresSummary& BundleAdjustmentSolverWithCpuReference::summary() const {
  return summary_;
}

SparseLeastSquaresOptions BundleAdjustmentSolverWithCpuReference::DefaultOptions() {
  SparseLeastSquaresOptions options;
  options.initial_radius = kInitialRadius_;
  options.max_radius = kMaxRadius_;
  options.max_iteration_count = core::ports::BundleAdjustmentSolver::kMaxIterationCount_;
  return options;
}

}  // namespace phase::infrastructure::sfm
