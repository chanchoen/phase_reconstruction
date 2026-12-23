#include "phase/gaussian_splat_reconstructor.h"

#include "apps/library/depth_estimator_factory_composer.h"
#include "apps/library/gaussian_splat_reconstruction_orchestrator.h"
#include "apps/library/structure_from_motion_composer.h"
#include "core/ports/reconstruction/depth_estimator_factory.h"
#include "infrastructure/splat/training/splat_rasterizer_factory_with_vulkan.h"

namespace phase {

GaussianSplatReconstructor::GaussianSplatReconstructor(
    const std::filesystem::path& models_directory)
    : models_directory_(models_directory) {}

std::shared_ptr<const ReconstructedGaussianSplats> GaussianSplatReconstructor::Run(
    const ImageSequence& images, ImageOrder image_order, GaussianSplatQuality quality,
    std::size_t iterations_per_image, ReconstructionObserver& observer,
    std::stop_token stop_token) const {
  const std::shared_ptr<core::ports::DepthEstimatorFactory> depth_estimator_factory =
      apps::library::DepthEstimatorFactoryComposer::Run(models_directory_);
  infrastructure::splat::SplatRasterizerFactoryWithVulkan rasterizer_factory;
  return apps::library::GaussianSplatReconstructionOrchestrator::Run(
      apps::library::StructureFromMotionComposer::Run(), *depth_estimator_factory,
      rasterizer_factory, quality, iterations_per_image, images, image_order, observer, stop_token);
}

}  // namespace phase
