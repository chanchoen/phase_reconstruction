#include "phase/point_cloud_reconstructor.h"

#include <optional>

#include "apps/library/depth_estimator_factory_composer.h"
#include "apps/library/reconstructed_point_cloud_converter.h"
#include "apps/library/structure_from_motion_composer.h"
#include "apps/library/surface_reconstruction_orchestrator.h"
#include "core/ports/reconstruction/depth_estimator_factory.h"

namespace phase {

PointCloudReconstructor::PointCloudReconstructor(const std::filesystem::path& models_directory)
    : models_directory_(models_directory) {}

std::shared_ptr<const ReconstructedPointCloud> PointCloudReconstructor::Run(
    const ImageSequence& images, ImageOrder image_order, ReconstructionObserver& observer,
    std::stop_token stop_token) const {
  const std::shared_ptr<core::ports::DepthEstimatorFactory> depth_estimator_factory =
      apps::library::DepthEstimatorFactoryComposer::Run(models_directory_);
  const std::optional<apps::library::ReconstructedSurface> surface =
      apps::library::SurfaceReconstructionOrchestrator::Run(
          apps::library::StructureFromMotionComposer::Run(), *depth_estimator_factory, images,
          image_order, observer, stop_token);
  if (!surface.has_value()) {
    return nullptr;
  }
  return apps::library::ReconstructedPointCloudConverter::Run(
      *surface->surface_points().point_cloud());
}

}  // namespace phase
