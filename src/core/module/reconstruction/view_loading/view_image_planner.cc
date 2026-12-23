#include "core/module/reconstruction/view_loading/view_image_planner.h"

#include <cstdint>
#include <filesystem>
#include <map>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "core/geometry/image/undistorted_view_key_calculator.h"
#include "core/geometry/image/undistortion_map_generator.h"
#include "core/io/path/text_path_converter.h"
#include "core/io/pose_model/distorted_camera_converter.h"
#include "core/io/pose_model/pinhole_camera_converter.h"
#include "domain/frame/pinhole_camera.h"

namespace phase::core::module {

void ViewImagePlanner::Run(const domain::frame::SparseModel& model,
                           const OptimizationViewLoadingOptions& options, ViewLoadingResult* result,
                           ViewImageLoadingState* state) {
  state->plans().reserve(model.images().size());
  for (const auto& image : model.images()) {
    state->plans().push_back(PlanView(model, image, options, result, state));
  }
}

ViewImagePlan ViewImagePlanner::PlanView(const domain::frame::SparseModel& model,
                                         const domain::frame::SparseImage& image,
                                         const OptimizationViewLoadingOptions& options,
                                         ViewLoadingResult* result, ViewImageLoadingState* state) {
  ViewImagePlan plan;
  plan.set_image(&image);
  const std::map<std::uint32_t, domain::frame::SparseCamera>::const_iterator sparse_camera =
      model.cameras().find(image.camera_id());
  if (sparse_camera == model.cameras().end()) {
    plan.set_skip_reason(ViewImageSkipReason::kUnsupportedCameraModel);
    return plan;
  }
  plan.set_sparse_camera(&sparse_camera->second);
  const std::optional<domain::frame::PinholeCamera> camera =
      io::PinholeCameraConverter::Run(sparse_camera->second, image);
  std::optional<domain::frame::DistortedCamera> distorted_camera;
  if (!camera.has_value()) {
    plan.set_skip_reason(
        PlanDistortedCamera(sparse_camera->second, image, options, &distorted_camera));
    if (plan.skip_reason().has_value()) {
      return plan;
    }
  }
  plan.set_skip_reason(PlanStoredImage(image.name(), options, &plan));
  if (plan.skip_reason().has_value()) {
    return plan;
  }
  if (!distorted_camera.has_value()) {
    plan.camera() = *camera;
    return plan;
  }
  PlanUndistortion(*distorted_camera, options, result, state, &plan);
  return plan;
}

std::optional<ViewImageSkipReason> ViewImagePlanner::PlanDistortedCamera(
    const domain::frame::SparseCamera& sparse_camera, const domain::frame::SparseImage& image,
    const OptimizationViewLoadingOptions& options,
    std::optional<domain::frame::DistortedCamera>* distorted_camera) {
  if (!io::DistortedCameraConverter::IsDistorted(sparse_camera)) {
    return ViewImageSkipReason::kInvalidCamera;
  }
  if (options.undistort() == UndistortionMode::kOff) {
    return ViewImageSkipReason::kDistortedCamera;
  }
  *distorted_camera = io::DistortedCameraConverter::Run(sparse_camera, image);
  if (!distorted_camera->has_value()) {
    return ViewImageSkipReason::kInvalidCamera;
  }
  return std::nullopt;
}

std::optional<ViewImageSkipReason> ViewImagePlanner::PlanStoredImage(
    const std::string& name, const OptimizationViewLoadingOptions& options, ViewImagePlan* plan) {
  if (!IsContainedName(name)) {
    return ViewImageSkipReason::kInvalidName;
  }
  const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>::const_iterator
      stored = options.stored_images().find(name);
  if (stored == options.stored_images().end() || stored->second == nullptr) {
    return ViewImageSkipReason::kMissingFile;
  }
  plan->set_stored_source(stored->second);
  return std::nullopt;
}

void ViewImagePlanner::PlanUndistortion(const domain::frame::DistortedCamera& distorted_camera,
                                        const OptimizationViewLoadingOptions& options,
                                        ViewLoadingResult* result, ViewImageLoadingState* state,
                                        ViewImagePlan* plan) {
  const CameraUndistortion& undistortion =
      ResolveUndistortion(*plan->sparse_camera(), distorted_camera, options, result, state);
  if (undistortion.map() == nullptr) {
    plan->set_skip_reason(ViewImageSkipReason::kUndistortionFailed);
    return;
  }
  plan->set_undistortion(&undistortion);
  plan->camera() = undistortion.intrinsics().camera();
  plan->camera().rotation_camera_from_world() =
      distorted_camera.pinhole().rotation_camera_from_world();
  plan->camera().translation_camera_from_world() =
      distorted_camera.pinhole().translation_camera_from_world();
}

bool ViewImagePlanner::IsContainedName(const std::string& name) {
  const std::filesystem::path relative = io::TextPathConverter::Run(name);
  if (name.empty() || relative.has_root_name() || relative.has_root_directory()) {
    return false;
  }
  for (const auto& component : relative) {
    if (component == "..") {
      return false;
    }
  }
  return true;
}

const CameraUndistortion& ViewImagePlanner::ResolveUndistortion(
    const domain::frame::SparseCamera& sparse_camera, const domain::frame::DistortedCamera& camera,
    const OptimizationViewLoadingOptions& options, ViewLoadingResult* result,
    ViewImageLoadingState* state) {
  const std::map<std::uint32_t, CameraUndistortion>::const_iterator known =
      state->undistortions().find(sparse_camera.camera_id());
  if (known != state->undistortions().end()) {
    return known->second;
  }
  CameraUndistortion& undistortion = state->undistortions()[sparse_camera.camera_id()];
  const std::optional<geometry::UndistortedPinholeIntrinsics> intrinsics =
      geometry::UndistortedPinholeIntrinsicsCalculator::Run(camera);
  if (!intrinsics.has_value()) {
    return undistortion;
  }
  undistortion.intrinsics() = *intrinsics;
  undistortion.set_map(geometry::UndistortionMapGenerator::Run(camera, intrinsics->camera()));
  UndistortedViewCamera undistorted_camera;
  undistorted_camera.set_camera_id(sparse_camera.camera_id());
  undistorted_camera.set_intrinsics(*intrinsics);
  result->image_loading().undistorted_cameras().push_back(undistorted_camera);
  undistortion.set_key(geometry::UndistortedViewKeyCalculator::Run(sparse_camera, *intrinsics,
                                                                   options.max_long_side()));
  return undistortion;
}

}  // namespace phase::core::module
