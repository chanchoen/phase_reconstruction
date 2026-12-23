#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_BUNDLE_ADJUSTMENT_SOLVER_WITH_CPU_REFERENCE_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_BUNDLE_ADJUSTMENT_SOLVER_WITH_CPU_REFERENCE_H_

#include <stop_token>

#include "core/ports/reconstruction/bundle_adjustment_solver.h"
#include "test_support/cpu_reference/sparse_least_squares_solver.h"

namespace phase::infrastructure::sfm {

class BundleAdjustmentSolverWithCpuReference final : public core::ports::BundleAdjustmentSolver {
 public:
  BundleAdjustmentSolverWithCpuReference() = default;
  BundleAdjustmentSolverWithCpuReference(const SparseLeastSquaresOptions& options,
                                         double huber_scale);

  domain::sfm::OptimizedReconstruction Run(const domain::sfm::SfmReconstruction& reconstruction,
                                           std::stop_token stop_token) override;

  const SparseLeastSquaresSummary& summary() const;
  static SparseLeastSquaresOptions DefaultOptions();

 private:
  static constexpr double kInitialRadius_ = 1e4;
  static constexpr double kMaxRadius_ = 1e10;

  SparseLeastSquaresOptions options_ = DefaultOptions();
  double huber_scale_ = core::ports::BundleAdjustmentSolver::kHuberScalePixels_;
  SparseLeastSquaresSummary summary_;
};

}  // namespace phase::infrastructure::sfm

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_BUNDLE_ADJUSTMENT_SOLVER_WITH_CPU_REFERENCE_H_
