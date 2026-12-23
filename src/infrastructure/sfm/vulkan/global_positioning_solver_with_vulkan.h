#ifndef INFRASTRUCTURE_SFM_VULKAN_GLOBAL_POSITIONING_SOLVER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SFM_VULKAN_GLOBAL_POSITIONING_SOLVER_WITH_VULKAN_H_

#include <memory>
#include <stop_token>

#include "core/ports/reconstruction/global_positioning_solver.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"

namespace phase::infrastructure::sfm {

class GlobalPositioningSolverWithVulkan final : public core::ports::GlobalPositioningSolver {
 public:
  explicit GlobalPositioningSolverWithVulkan(std::shared_ptr<StructureFromMotionDevice> device);

  domain::sfm::OptimizedReconstruction Run(const domain::sfm::SfmReconstruction& reconstruction,
                                           std::stop_token stop_token) override;

 private:
  static constexpr double kInitialRadius_ = 1e3;
  static constexpr double kMaxRadius_ = 1e8;
  static constexpr double kCostWindowTolerance_ = 5e-3;

  std::shared_ptr<StructureFromMotionDevice> device_;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_GLOBAL_POSITIONING_SOLVER_WITH_VULKAN_H_
