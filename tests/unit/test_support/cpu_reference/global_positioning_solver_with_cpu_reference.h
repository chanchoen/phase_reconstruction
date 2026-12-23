#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GLOBAL_POSITIONING_SOLVER_WITH_CPU_REFERENCE_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GLOBAL_POSITIONING_SOLVER_WITH_CPU_REFERENCE_H_

#include <stop_token>

#include "core/ports/reconstruction/global_positioning_solver.h"
#include "test_support/cpu_reference/sparse_least_squares_solver.h"

namespace phase::infrastructure::sfm {

class GlobalPositioningSolverWithCpuReference final : public core::ports::GlobalPositioningSolver {
 public:
  GlobalPositioningSolverWithCpuReference() = default;
  GlobalPositioningSolverWithCpuReference(const SparseLeastSquaresOptions& options,
                                          double huber_scale);

  domain::sfm::OptimizedReconstruction Run(const domain::sfm::SfmReconstruction& reconstruction,
                                           std::stop_token stop_token) override;

  const SparseLeastSquaresSummary& summary() const;
  static SparseLeastSquaresOptions DefaultOptions();

 private:
  static constexpr double kInitialRadius_ = 1e3;
  static constexpr double kMaxRadius_ = 1e8;

  SparseLeastSquaresOptions options_ = DefaultOptions();
  double huber_scale_ = core::ports::GlobalPositioningSolver::kHuberScale_;
  SparseLeastSquaresSummary summary_;
};

}  // namespace phase::infrastructure::sfm

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GLOBAL_POSITIONING_SOLVER_WITH_CPU_REFERENCE_H_
