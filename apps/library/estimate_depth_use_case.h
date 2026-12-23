#ifndef APPS_LIBRARY_ESTIMATE_DEPTH_USE_CASE_H_
#define APPS_LIBRARY_ESTIMATE_DEPTH_USE_CASE_H_

#include <memory>
#include <optional>
#include <stop_token>

#include "core/cache/view_image_cache.h"
#include "core/module/reconstruction/depth_estimation/depth_surface_point_flow.h"
#include "core/module/reconstruction/pose_solve/pose_solve_with_sfm.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/depth_estimator_factory.h"

namespace phase::apps::library {

class EstimateDepthUseCase {
 public:
  static std::optional<core::module::DepthSurfacePoints> Run(
      const core::module::PoseSolveWithSfmResult& solved,
      core::ports::DepthEstimatorFactory& estimator_factory,
      core::cache::ViewImageCache& view_image_cache,
      std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_ESTIMATE_DEPTH_USE_CASE_H_
