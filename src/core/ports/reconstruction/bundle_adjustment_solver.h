#ifndef CORE_PORTS_RECONSTRUCTION_BUNDLE_ADJUSTMENT_SOLVER_H_
#define CORE_PORTS_RECONSTRUCTION_BUNDLE_ADJUSTMENT_SOLVER_H_

#include <cstddef>
#include <stop_token>

#include "domain/sfm/optimized_reconstruction.h"
#include "domain/sfm/sfm_reconstruction.h"

namespace phase::core::ports {

class BundleAdjustmentSolver {
 public:
  virtual ~BundleAdjustmentSolver() = default;

  virtual domain::sfm::OptimizedReconstruction Run(
      const domain::sfm::SfmReconstruction& reconstruction, std::stop_token stop_token) = 0;

  static constexpr double kHuberScalePixels_ = 1.0;
  static constexpr std::size_t kMaxIterationCount_ = 100;

 protected:
  BundleAdjustmentSolver() = default;
  BundleAdjustmentSolver(const BundleAdjustmentSolver&) = default;
  BundleAdjustmentSolver& operator=(const BundleAdjustmentSolver&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_BUNDLE_ADJUSTMENT_SOLVER_H_
