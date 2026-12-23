#include "infrastructure/sfm/vulkan/bundle_adjustment_solver_with_vulkan.h"

#include <stdexcept>
#include <utility>

#include "infrastructure/sfm/vulkan/bundle_adjustment_state.h"
#include "infrastructure/sfm/vulkan/levenberg_marquardt_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"

namespace phase::infrastructure::sfm {

BundleAdjustmentSolverWithVulkan::BundleAdjustmentSolverWithVulkan(
    std::shared_ptr<StructureFromMotionDevice> device)
    : device_(std::move(device)) {
  if (device_ == nullptr) {
    throw std::invalid_argument("The solver needs a structure from motion device.");
  }
}

domain::sfm::OptimizedReconstruction BundleAdjustmentSolverWithVulkan::Run(
    const domain::sfm::SfmReconstruction& reconstruction, std::stop_token stop_token) {
  BundleAdjustmentState state(reconstruction,
                              core::ports::BundleAdjustmentSolver::kHuberScalePixels_);
  LevenbergMarquardtOptions options;
  options.set_max_iteration_count(core::ports::BundleAdjustmentSolver::kMaxIterationCount_);
  options.set_huber_scale(core::ports::BundleAdjustmentSolver::kHuberScalePixels_);
  const VulkanLeastSquaresKernelSet kernels =
      state.HasTangentialDistortion()
          ? SparseLeastSquaresKernels::BundleAdjustmentWithTangentialDistortion()
          : SparseLeastSquaresKernels::BundleAdjustment();
  return LevenbergMarquardtSolverWithVulkan::Run(*device_, kernels, state, reconstruction, options,
                                                 stop_token);
}

}  // namespace phase::infrastructure::sfm
