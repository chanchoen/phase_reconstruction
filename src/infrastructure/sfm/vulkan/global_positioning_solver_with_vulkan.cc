#include "infrastructure/sfm/vulkan/global_positioning_solver_with_vulkan.h"

#include <stdexcept>
#include <utility>

#include "infrastructure/sfm/vulkan/global_positioning_state.h"
#include "infrastructure/sfm/vulkan/levenberg_marquardt_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"

namespace phase::infrastructure::sfm {

GlobalPositioningSolverWithVulkan::GlobalPositioningSolverWithVulkan(
    std::shared_ptr<StructureFromMotionDevice> device)
    : device_(std::move(device)) {
  if (device_ == nullptr) {
    throw std::invalid_argument("The solver needs a structure from motion device.");
  }
}

domain::sfm::OptimizedReconstruction GlobalPositioningSolverWithVulkan::Run(
    const domain::sfm::SfmReconstruction& reconstruction, std::stop_token stop_token) {
  GlobalPositioningState state(reconstruction, core::ports::GlobalPositioningSolver::kHuberScale_);
  LevenbergMarquardtOptions options;
  options.set_initial_radius(kInitialRadius_);
  options.set_max_radius(kMaxRadius_);
  options.set_max_iteration_count(core::ports::GlobalPositioningSolver::kMaxIterationCount_);
  options.set_huber_scale(core::ports::GlobalPositioningSolver::kHuberScale_);
  options.set_cost_window_tolerance(kCostWindowTolerance_);
  return LevenbergMarquardtSolverWithVulkan::Run(*device_,
                                                 SparseLeastSquaresKernels::GlobalPositioning(),
                                                 state, reconstruction, options, stop_token);
}

}  // namespace phase::infrastructure::sfm
