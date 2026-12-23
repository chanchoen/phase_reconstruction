#include "apps/library/surface_reconstruction_orchestrator.h"

#include <cstddef>
#include <map>
#include <string>
#include <utility>

#include "apps/library/decode_images_use_case.h"
#include "apps/library/estimate_depth_use_case.h"
#include "apps/library/progress_reporter_with_observer.h"
#include "apps/library/sfm_matcher_choice_calculator.h"
#include "apps/library/solve_poses_use_case.h"
#include "domain/frame/view_image_source.h"

namespace phase::apps::library {

const core::module::PoseSolveWithSfmResult& ReconstructedSurface::solved() const {
  return solved_;
}

core::module::PoseSolveWithSfmResult& ReconstructedSurface::solved() {
  return solved_;
}

const core::module::DepthSurfacePoints& ReconstructedSurface::surface_points() const {
  return surface_points_;
}

core::module::DepthSurfacePoints& ReconstructedSurface::surface_points() {
  return surface_points_;
}

const std::shared_ptr<core::cache::ViewImageCache>& ReconstructedSurface::view_image_cache() const {
  return view_image_cache_;
}

void ReconstructedSurface::set_view_image_cache(
    std::shared_ptr<core::cache::ViewImageCache> view_image_cache) {
  view_image_cache_ = std::move(view_image_cache);
}

std::optional<ReconstructedSurface> SurfaceReconstructionOrchestrator::Run(
    const StructureFromMotionPorts& structure_from_motion_ports,
    core::ports::DepthEstimatorFactory& depth_estimator_factory, const ImageSequence& images,
    ImageOrder image_order, ReconstructionObserver& observer, std::stop_token stop_token) {
  ReconstructedSurface surface;
  surface.set_view_image_cache(std::make_shared<core::cache::ViewImageCache>());
  const std::optional<domain::frame::CaptureSet> frames = DecodeImagesUseCase::Run(
      images, *surface.view_image_cache(),
      std::make_shared<ProgressReporterWithObserver>(observer, ReconstructionStage::kDecodeImages),
      stop_token);
  if (!frames.has_value()) {
    return std::nullopt;
  }
  if (frames->image_names().size() < images.size()) {
    observer.OnUndecodableImages(images.size() - frames->image_names().size(), images.size());
  }
  surface.solved() = SolvePoses(structure_from_motion_ports, *frames, image_order,
                                surface.view_image_cache(), observer, stop_token);
  if (surface.solved().is_stopped() || stop_token.stop_requested()) {
    return std::nullopt;
  }
  observer.OnRegisteredImages(surface.solved().registration().registered_count(),
                              frames->image_names().size());
  std::optional<core::module::DepthSurfacePoints> surface_points = EstimateDepthUseCase::Run(
      surface.solved(), depth_estimator_factory, *surface.view_image_cache(),
      std::make_shared<ProgressReporterWithObserver>(observer, ReconstructionStage::kEstimateDepth),
      stop_token);
  if (!surface_points.has_value()) {
    return std::nullopt;
  }
  surface.surface_points() = std::move(*surface_points);
  return surface;
}

core::module::PoseSolveWithSfmResult SurfaceReconstructionOrchestrator::SolvePoses(
    const StructureFromMotionPorts& structure_from_motion_ports,
    const domain::frame::CaptureSet& frames, ImageOrder image_order,
    std::shared_ptr<core::cache::ViewImageCache> view_image_cache, ReconstructionObserver& observer,
    std::stop_token stop_token) {
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  for (std::size_t view_index = 0; view_index < frames.views().size(); ++view_index) {
    sources.emplace(frames.image_names()[view_index], frames.views()[view_index].image().source());
  }
  core::module::PoseSolveWithSfmOptions options;
  options.set_matcher(SfmMatcherChoiceCalculator::Run(image_order, frames.image_names().size()));
  options.set_stored_images(sources);
  options.set_view_image_cache(std::move(view_image_cache));
  return SolvePosesUseCase::Run(
      frames.image_names(), options, structure_from_motion_ports.feature_extractor(),
      structure_from_motion_ports.feature_matcher(), structure_from_motion_ports.sparse_mapper(),
      std::make_shared<ProgressReporterWithObserver>(observer, ReconstructionStage::kSolvePoses),
      stop_token);
}

}  // namespace phase::apps::library
