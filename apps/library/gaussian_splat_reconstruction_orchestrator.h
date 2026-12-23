#ifndef APPS_LIBRARY_GAUSSIAN_SPLAT_RECONSTRUCTION_ORCHESTRATOR_H_
#define APPS_LIBRARY_GAUSSIAN_SPLAT_RECONSTRUCTION_ORCHESTRATOR_H_

#include <memory>
#include <stop_token>

#include "apps/library/structure_from_motion_composer.h"
#include "core/ports/reconstruction/depth_estimator_factory.h"
#include "core/ports/reconstruction/splat_rasterizer_factory.h"
#include "domain/splat/optimization_settings.h"
#include "phase/gaussian_splat_reconstructor.h"
#include "phase/image_sequence.h"
#include "phase/reconstructed_gaussian_splats.h"
#include "phase/reconstruction_observer.h"

namespace phase::apps::library {

class GaussianSplatReconstructionOrchestrator {
 public:
  static std::shared_ptr<const ReconstructedGaussianSplats> Run(
      const StructureFromMotionPorts& structure_from_motion_ports,
      core::ports::DepthEstimatorFactory& depth_estimator_factory,
      core::ports::SplatRasterizerFactory& rasterizer_factory, GaussianSplatQuality quality,
      std::size_t iterations_per_image, const ImageSequence& images, ImageOrder image_order,
      ReconstructionObserver& observer, std::stop_token stop_token);

 private:
  static domain::splat::OptimizationQuality ConvertQuality(GaussianSplatQuality quality);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_GAUSSIAN_SPLAT_RECONSTRUCTION_ORCHESTRATOR_H_
