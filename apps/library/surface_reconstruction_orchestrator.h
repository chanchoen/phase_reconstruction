#ifndef APPS_LIBRARY_SURFACE_RECONSTRUCTION_ORCHESTRATOR_H_
#define APPS_LIBRARY_SURFACE_RECONSTRUCTION_ORCHESTRATOR_H_

#include <memory>
#include <optional>
#include <stop_token>

#include "apps/library/structure_from_motion_composer.h"
#include "core/cache/view_image_cache.h"
#include "core/module/reconstruction/depth_estimation/depth_surface_point_flow.h"
#include "core/module/reconstruction/pose_solve/pose_solve_with_sfm.h"
#include "core/ports/reconstruction/depth_estimator_factory.h"
#include "domain/frame/capture_set.h"
#include "phase/image_sequence.h"
#include "phase/reconstruction_observer.h"

namespace phase::apps::library {

class ReconstructedSurface {
 public:
  const core::module::PoseSolveWithSfmResult& solved() const;
  core::module::PoseSolveWithSfmResult& solved();
  const core::module::DepthSurfacePoints& surface_points() const;
  core::module::DepthSurfacePoints& surface_points();
  const std::shared_ptr<core::cache::ViewImageCache>& view_image_cache() const;
  void set_view_image_cache(std::shared_ptr<core::cache::ViewImageCache> view_image_cache);

 private:
  core::module::PoseSolveWithSfmResult solved_;
  core::module::DepthSurfacePoints surface_points_;
  std::shared_ptr<core::cache::ViewImageCache> view_image_cache_;
};

class SurfaceReconstructionOrchestrator {
 public:
  static std::optional<ReconstructedSurface> Run(
      const StructureFromMotionPorts& structure_from_motion_ports,
      core::ports::DepthEstimatorFactory& depth_estimator_factory, const ImageSequence& images,
      ImageOrder image_order, ReconstructionObserver& observer, std::stop_token stop_token);

 private:
  static core::module::PoseSolveWithSfmResult SolvePoses(
      const StructureFromMotionPorts& structure_from_motion_ports,
      const domain::frame::CaptureSet& frames, ImageOrder image_order,
      std::shared_ptr<core::cache::ViewImageCache> view_image_cache,
      ReconstructionObserver& observer, std::stop_token stop_token);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_SURFACE_RECONSTRUCTION_ORCHESTRATOR_H_
