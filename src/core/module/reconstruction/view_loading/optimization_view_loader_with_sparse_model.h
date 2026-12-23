#ifndef CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADER_WITH_SPARSE_MODEL_H_
#define CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADER_WITH_SPARSE_MODEL_H_

#include <memory>
#include <optional>
#include <stop_token>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "core/geometry/image/undistortion_map_generator.h"
#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"
#include "core/module/reconstruction/view_loading/view_image_loading_state.h"
#include "core/module/reconstruction/view_loading/view_loading_result.h"
#include "core/ports/common/null_progress_reporter.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/distorted_camera.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/sparse_model.h"
#include "domain/frame/view_image.h"
#include "domain/frame/view_image_source.h"

namespace phase::core::module {

class OptimizationViewLoaderWithSparseModel {
 public:
  static ViewLoadingResult Run(const domain::frame::SparseModel& model,
                               const OptimizationViewLoadingOptions& options,
                               std::shared_ptr<ports::ProgressReporter> progress_reporter =
                                   std::make_shared<ports::NullProgressReporter>(),
                               std::stop_token stop_token = {});

 private:
  static std::optional<OptimizationViewLoadingFailure> FindInputFailure(
      const OptimizationViewLoadingOptions& options);
  static domain::frame::SparseModel ScaleCamerasToStoredImages(
      const domain::frame::SparseModel& model, const OptimizationViewLoadingOptions& options);
  static void CollectOutcomes(ViewImageLoadingState* state, ViewLoadingResult* result);

  static constexpr int kFirstTurnedOrientation_ = 5;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADER_WITH_SPARSE_MODEL_H_
