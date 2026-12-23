#include "core/module/reconstruction/view_loading/view_image_loading_state.h"

#include <utility>

namespace phase::core::module {

const geometry::UndistortedPinholeIntrinsics& CameraUndistortion::intrinsics() const {
  return intrinsics_;
}

geometry::UndistortedPinholeIntrinsics& CameraUndistortion::intrinsics() {
  return intrinsics_;
}

void CameraUndistortion::set_intrinsics(const geometry::UndistortedPinholeIntrinsics& intrinsics) {
  intrinsics_ = intrinsics;
}

const std::shared_ptr<const geometry::UndistortionMap>& CameraUndistortion::map() const {
  return map_;
}

void CameraUndistortion::set_map(std::shared_ptr<const geometry::UndistortionMap> map) {
  map_ = std::move(map);
}

const std::string& CameraUndistortion::key() const {
  return key_;
}

void CameraUndistortion::set_key(const std::string& key) {
  key_ = key;
}

const domain::frame::SparseImage* ViewImagePlan::image() const {
  return image_;
}

void ViewImagePlan::set_image(const domain::frame::SparseImage* image) {
  image_ = image;
}

const std::optional<ViewImageSkipReason>& ViewImagePlan::skip_reason() const {
  return skip_reason_;
}

void ViewImagePlan::set_skip_reason(const std::optional<ViewImageSkipReason>& skip_reason) {
  skip_reason_ = skip_reason;
}

const domain::frame::PinholeCamera& ViewImagePlan::camera() const {
  return camera_;
}

domain::frame::PinholeCamera& ViewImagePlan::camera() {
  return camera_;
}

void ViewImagePlan::set_camera(const domain::frame::PinholeCamera& camera) {
  camera_ = camera;
}

const domain::frame::SparseCamera* ViewImagePlan::sparse_camera() const {
  return sparse_camera_;
}

void ViewImagePlan::set_sparse_camera(const domain::frame::SparseCamera* sparse_camera) {
  sparse_camera_ = sparse_camera;
}

const CameraUndistortion* ViewImagePlan::undistortion() const {
  return undistortion_;
}

void ViewImagePlan::set_undistortion(const CameraUndistortion* undistortion) {
  undistortion_ = undistortion;
}

const std::shared_ptr<const domain::frame::ViewImageSource>& ViewImagePlan::stored_source() const {
  return stored_source_;
}

void ViewImagePlan::set_stored_source(
    std::shared_ptr<const domain::frame::ViewImageSource> stored_source) {
  stored_source_ = std::move(stored_source);
}

const std::optional<ViewImageSkipReason>& ViewImageOutcome::skip_reason() const {
  return skip_reason_;
}

void ViewImageOutcome::set_skip_reason(const std::optional<ViewImageSkipReason>& skip_reason) {
  skip_reason_ = skip_reason;
}

const domain::frame::OptimizationView& ViewImageOutcome::view() const {
  return view_;
}

domain::frame::OptimizationView& ViewImageOutcome::view() {
  return view_;
}

void ViewImageOutcome::set_view(const domain::frame::OptimizationView& view) {
  view_ = view;
}

bool ViewImageOutcome::is_undistorted() const {
  return is_undistorted_;
}

void ViewImageOutcome::set_is_undistorted(bool is_undistorted) {
  is_undistorted_ = is_undistorted;
}

bool ViewImageOutcome::is_cached() const {
  return is_cached_;
}

void ViewImageOutcome::set_is_cached(bool is_cached) {
  is_cached_ = is_cached;
}

const std::map<std::uint32_t, CameraUndistortion>& ViewImageLoadingState::undistortions() const {
  return undistortions_;
}

std::map<std::uint32_t, CameraUndistortion>& ViewImageLoadingState::undistortions() {
  return undistortions_;
}

void ViewImageLoadingState::set_undistortions(
    const std::map<std::uint32_t, CameraUndistortion>& undistortions) {
  undistortions_ = undistortions;
}

const std::vector<ViewImagePlan>& ViewImageLoadingState::plans() const {
  return plans_;
}

std::vector<ViewImagePlan>& ViewImageLoadingState::plans() {
  return plans_;
}

void ViewImageLoadingState::set_plans(const std::vector<ViewImagePlan>& plans) {
  plans_ = plans;
}

const std::vector<ViewImageOutcome>& ViewImageLoadingState::outcomes() const {
  return outcomes_;
}

std::vector<ViewImageOutcome>& ViewImageLoadingState::outcomes() {
  return outcomes_;
}

void ViewImageLoadingState::set_outcomes(const std::vector<ViewImageOutcome>& outcomes) {
  outcomes_ = outcomes;
}

}  // namespace phase::core::module
