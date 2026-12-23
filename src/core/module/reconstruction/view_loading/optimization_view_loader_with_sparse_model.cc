#include "core/module/reconstruction/view_loading/optimization_view_loader_with_sparse_model.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "core/io/pose_model/sparse_camera_resolution_converter.h"
#include "core/module/reconstruction/view_loading/view_image_decode_queue.h"
#include "core/module/reconstruction/view_loading/view_image_planner.h"

namespace phase::core::module {

ViewLoadingResult OptimizationViewLoaderWithSparseModel::Run(
    const domain::frame::SparseModel& model, const OptimizationViewLoadingOptions& options,
    std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token) {
  ViewLoadingResult result;
  if (const std::optional<OptimizationViewLoadingFailure> failure = FindInputFailure(options)) {
    result.image_loading().set_failure(*failure);
    return result;
  }
  const domain::frame::SparseModel scaled = ScaleCamerasToStoredImages(model, options);
  ViewImageLoadingState state;
  ViewImagePlanner::Run(scaled, options, &result, &state);
  ViewImageDecodeQueue::Run(options, *progress_reporter, stop_token, &state);
  CollectOutcomes(&state, &result);
  return result;
}

std::optional<OptimizationViewLoadingFailure>
OptimizationViewLoaderWithSparseModel::FindInputFailure(
    const OptimizationViewLoadingOptions& options) {
  if (options.max_long_side() < 0) {
    return OptimizationViewLoadingFailure::kNegativeMaxLongSide;
  }
  return std::nullopt;
}

domain::frame::SparseModel OptimizationViewLoaderWithSparseModel::ScaleCamerasToStoredImages(
    const domain::frame::SparseModel& model, const OptimizationViewLoadingOptions& options) {
  domain::frame::SparseModel scaled = model;
  std::set<std::uint32_t> visited;
  for (const auto& image : model.images()) {
    const std::map<std::string,
                   std::shared_ptr<const domain::frame::ViewImageSource>>::const_iterator stored =
        options.stored_images().find(image.name());
    const std::map<std::uint32_t, domain::frame::SparseCamera>::iterator camera =
        scaled.cameras().find(image.camera_id());
    if (stored == options.stored_images().end() || stored->second == nullptr ||
        camera == scaled.cameras().end() || !visited.insert(image.camera_id()).second) {
      continue;
    }
    const bool is_turned =
        options.reads_upright() && stored->second->orientation() >= kFirstTurnedOrientation_;
    const std::size_t width =
        static_cast<std::size_t>(is_turned ? stored->second->height() : stored->second->width());
    const std::size_t height =
        static_cast<std::size_t>(is_turned ? stored->second->width() : stored->second->height());
    if (camera->second.width() == width && camera->second.height() == height) {
      continue;
    }
    const std::optional<domain::frame::SparseCamera> resized =
        io::SparseCameraResolutionConverter::Run(camera->second, width, height);
    if (resized.has_value()) {
      camera->second = *resized;
    }
  }
  return scaled;
}

void OptimizationViewLoaderWithSparseModel::CollectOutcomes(ViewImageLoadingState* state,
                                                            ViewLoadingResult* result) {
  const std::vector<ViewImagePlan>& plans = state->plans();
  std::vector<ViewImageOutcome>& outcomes = state->outcomes();
  ImageViewLoading& image_loading = result->image_loading();
  for (std::size_t index = 0; index < plans.size(); ++index) {
    const ViewImagePlan& plan = plans[index];
    ViewImageOutcome& outcome = outcomes[index];
    const std::optional<ViewImageSkipReason> skip_reason =
        plan.skip_reason().has_value() ? plan.skip_reason() : outcome.skip_reason();
    if (skip_reason.has_value()) {
      SkippedViewImage skipped;
      skipped.set_name(plan.image()->name());
      skipped.set_reason(*skip_reason);
      skipped.set_camera_id(plan.image()->camera_id());
      result->skipped_images().push_back(skipped);
      continue;
    }
    if (outcome.view().image().width() == 0 || outcome.view().image().height() == 0) {
      continue;
    }
    if (outcome.is_undistorted()) {
      image_loading.set_undistorted_view_count(image_loading.undistorted_view_count() + 1);
      image_loading.set_cached_view_count(image_loading.cached_view_count() +
                                          (outcome.is_cached() ? 1 : 0));
    }
    result->views().push_back(std::move(outcome.view()));
    result->image_names().push_back(plan.image()->name());
  }
}

}  // namespace phase::core::module
