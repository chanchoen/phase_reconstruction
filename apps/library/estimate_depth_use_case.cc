#include "apps/library/estimate_depth_use_case.h"

#include <optional>
#include <stdexcept>
#include <utility>

#include "core/geometry/subset_selection/observed_point_row_calculator.h"

namespace phase::apps::library {

std::optional<core::module::DepthSurfacePoints> EstimateDepthUseCase::Run(
    const core::module::PoseSolveWithSfmResult& solved,
    core::ports::DepthEstimatorFactory& estimator_factory,
    core::cache::ViewImageCache& view_image_cache,
    std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token) {
  const core::ports::DepthModel model = estimator_factory.Create();
  if (model.estimator() == nullptr) {
    throw std::runtime_error("The depth model could not be loaded: " + model.reason());
  }
  std::optional<core::module::DepthSurfacePoints> surface_points =
      core::module::DepthSurfacePointFlow::Run(
          core::module::DepthSurfacePointOptions(), solved.loaded().views(),
          solved.model()->point_positions(),
          core::geometry::ObservedPointRowCalculator::Run(*solved.model(),
                                                          solved.loaded().image_names()),
          *model.estimator(), view_image_cache, std::move(progress), stop_token);
  if (!surface_points.has_value() || stop_token.stop_requested()) {
    return std::nullopt;
  }
  if (surface_points->fitted_view_count() == 0 || surface_points->point_cloud()->size() == 0) {
    throw std::runtime_error("No surface could be estimated from the images.");
  }
  return surface_points;
}

}  // namespace phase::apps::library
