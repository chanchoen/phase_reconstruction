#include "test_support/cpu_reference/global_positioning_solver_with_cpu_reference.h"

#include "test_support/cpu_reference/global_positioning_problem.h"

namespace phase::infrastructure::sfm {

GlobalPositioningSolverWithCpuReference::GlobalPositioningSolverWithCpuReference(
    const SparseLeastSquaresOptions& options, double huber_scale)
    : options_(options), huber_scale_(huber_scale) {}

domain::sfm::OptimizedReconstruction GlobalPositioningSolverWithCpuReference::Run(
    const domain::sfm::SfmReconstruction& reconstruction, std::stop_token stop_token) {
  GlobalPositioningProblem<double> problem(reconstruction, huber_scale_);
  summary_ = SparseLeastSquaresSolver<GlobalPositioningProblem<double>>::Run(&problem, options_,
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

const SparseLeastSquaresSummary& GlobalPositioningSolverWithCpuReference::summary() const {
  return summary_;
}

SparseLeastSquaresOptions GlobalPositioningSolverWithCpuReference::DefaultOptions() {
  SparseLeastSquaresOptions options;
  options.initial_radius = kInitialRadius_;
  options.max_radius = kMaxRadius_;
  options.max_iteration_count = core::ports::GlobalPositioningSolver::kMaxIterationCount_;
  return options;
}

}  // namespace phase::infrastructure::sfm
