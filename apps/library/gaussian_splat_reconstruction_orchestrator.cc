#include "apps/library/gaussian_splat_reconstruction_orchestrator.h"

#include <optional>

#include "apps/library/initialize_splats_use_case.h"
#include "apps/library/optimize_gaussians_use_case.h"
#include "apps/library/progress_reporter_with_observer.h"
#include "apps/library/reconstructed_gaussian_splats_converter.h"
#include "apps/library/surface_reconstruction_orchestrator.h"
#include "core/module/reconstruction/depth_estimation/sparse_point_cloud_merge_calculator.h"
#include "domain/splat/gaussian_set.h"

namespace phase::apps::library {

std::shared_ptr<const ReconstructedGaussianSplats> GaussianSplatReconstructionOrchestrator::Run(
    const StructureFromMotionPorts& structure_from_motion_ports,
    core::ports::DepthEstimatorFactory& depth_estimator_factory,
    core::ports::SplatRasterizerFactory& rasterizer_factory, GaussianSplatQuality quality,
    std::size_t iterations_per_image, const ImageSequence& images, ImageOrder image_order,
    ReconstructionObserver& observer, std::stop_token stop_token) {
  const std::optional<ReconstructedSurface> surface =
      SurfaceReconstructionOrchestrator::Run(structure_from_motion_ports, depth_estimator_factory,
                                             images, image_order, observer, stop_token);
  if (!surface.has_value()) {
    return nullptr;
  }
  const InitializedSplats initialized = InitializeSplatsUseCase::Run(
      *surface->solved().model(), surface->surface_points().point_cloud().get(),
      surface->surface_points().point_views()->spacing(),
      core::module::SparsePointCloudMergeCalculator::kDefaultPointBudget_);
  const std::shared_ptr<const domain::splat::GaussianSet> gaussians = OptimizeGaussiansUseCase::Run(
      ConvertQuality(quality), iterations_per_image, initialized.gaussians(),
      surface->solved().loaded().views(), rasterizer_factory, surface->view_image_cache(),
      std::make_shared<ProgressReporterWithObserver>(observer,
                                                     ReconstructionStage::kOptimizeGaussians),
      stop_token);
  if (gaussians == nullptr) {
    return nullptr;
  }
  return ReconstructedGaussianSplatsConverter::Run(*gaussians);
}

domain::splat::OptimizationQuality GaussianSplatReconstructionOrchestrator::ConvertQuality(
    GaussianSplatQuality quality) {
  switch (quality) {
    case GaussianSplatQuality::kDraft:
      return domain::splat::OptimizationQuality::kDraft;
    case GaussianSplatQuality::kHigh:
      return domain::splat::OptimizationQuality::kHigh;
    case GaussianSplatQuality::kStandard:
      break;
  }
  return domain::splat::OptimizationQuality::kStandard;
}

}  // namespace phase::apps::library
