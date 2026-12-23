#ifndef INFRASTRUCTURE_SFM_VULKAN_BUNDLE_ADJUSTMENT_SOLVER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SFM_VULKAN_BUNDLE_ADJUSTMENT_SOLVER_WITH_VULKAN_H_

#include <memory>
#include <stop_token>

#include "core/ports/reconstruction/bundle_adjustment_solver.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"

namespace phase::infrastructure::sfm {

class BundleAdjustmentSolverWithVulkan final : public core::ports::BundleAdjustmentSolver {
 public:
  explicit BundleAdjustmentSolverWithVulkan(std::shared_ptr<StructureFromMotionDevice> device);

  domain::sfm::OptimizedReconstruction Run(const domain::sfm::SfmReconstruction& reconstruction,
                                           std::stop_token stop_token) override;

 private:
  std::shared_ptr<StructureFromMotionDevice> device_;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_BUNDLE_ADJUSTMENT_SOLVER_WITH_VULKAN_H_
