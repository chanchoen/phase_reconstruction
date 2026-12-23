#ifndef CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_PLANNER_H_
#define CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_PLANNER_H_

#include <optional>
#include <string>

#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"
#include "core/module/reconstruction/view_loading/view_image_loading_state.h"
#include "core/module/reconstruction/view_loading/view_loading_result.h"
#include "domain/frame/distorted_camera.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::module {

class ViewImagePlanner {
 public:
  static void Run(const domain::frame::SparseModel& model,
                  const OptimizationViewLoadingOptions& options, ViewLoadingResult* result,
                  ViewImageLoadingState* state);

 private:
  static bool IsContainedName(const std::string& name);
  static ViewImagePlan PlanView(const domain::frame::SparseModel& model,
                                const domain::frame::SparseImage& image,
                                const OptimizationViewLoadingOptions& options,
                                ViewLoadingResult* result, ViewImageLoadingState* state);
  static std::optional<ViewImageSkipReason> PlanDistortedCamera(
      const domain::frame::SparseCamera& sparse_camera, const domain::frame::SparseImage& image,
      const OptimizationViewLoadingOptions& options,
      std::optional<domain::frame::DistortedCamera>* distorted_camera);
  static std::optional<ViewImageSkipReason> PlanStoredImage(
      const std::string& name, const OptimizationViewLoadingOptions& options, ViewImagePlan* plan);
  static void PlanUndistortion(const domain::frame::DistortedCamera& distorted_camera,
                               const OptimizationViewLoadingOptions& options,
                               ViewLoadingResult* result, ViewImageLoadingState* state,
                               ViewImagePlan* plan);
  static const CameraUndistortion& ResolveUndistortion(
      const domain::frame::SparseCamera& sparse_camera,
      const domain::frame::DistortedCamera& camera, const OptimizationViewLoadingOptions& options,
      ViewLoadingResult* result, ViewImageLoadingState* state);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_PLANNER_H_
