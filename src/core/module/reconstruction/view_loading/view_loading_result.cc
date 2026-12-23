#include "core/module/reconstruction/view_loading/view_loading_result.h"

#include <utility>

namespace phase::core::module {

const std::string& SkippedViewImage::name() const {
  return name_;
}

void SkippedViewImage::set_name(const std::string& name) {
  name_ = name;
}

ViewImageSkipReason SkippedViewImage::reason() const {
  return reason_;
}

void SkippedViewImage::set_reason(ViewImageSkipReason reason) {
  reason_ = reason;
}

std::uint32_t SkippedViewImage::camera_id() const {
  return camera_id_;
}

void SkippedViewImage::set_camera_id(std::uint32_t camera_id) {
  camera_id_ = camera_id;
}

std::uint32_t UndistortedViewCamera::camera_id() const {
  return camera_id_;
}

void UndistortedViewCamera::set_camera_id(std::uint32_t camera_id) {
  camera_id_ = camera_id;
}

const geometry::UndistortedPinholeIntrinsics& UndistortedViewCamera::intrinsics() const {
  return intrinsics_;
}

geometry::UndistortedPinholeIntrinsics& UndistortedViewCamera::intrinsics() {
  return intrinsics_;
}

void UndistortedViewCamera::set_intrinsics(
    const geometry::UndistortedPinholeIntrinsics& intrinsics) {
  intrinsics_ = intrinsics;
}

const std::vector<UndistortedViewCamera>& ImageViewLoading::undistorted_cameras() const {
  return undistorted_cameras_;
}

std::vector<UndistortedViewCamera>& ImageViewLoading::undistorted_cameras() {
  return undistorted_cameras_;
}

void ImageViewLoading::set_undistorted_cameras(
    const std::vector<UndistortedViewCamera>& undistorted_cameras) {
  undistorted_cameras_ = undistorted_cameras;
}

std::size_t ImageViewLoading::undistorted_view_count() const {
  return undistorted_view_count_;
}

void ImageViewLoading::set_undistorted_view_count(std::size_t undistorted_view_count) {
  undistorted_view_count_ = undistorted_view_count;
}

std::size_t ImageViewLoading::cached_view_count() const {
  return cached_view_count_;
}

void ImageViewLoading::set_cached_view_count(std::size_t cached_view_count) {
  cached_view_count_ = cached_view_count;
}

OptimizationViewLoadingFailure ImageViewLoading::failure() const {
  return failure_;
}

void ImageViewLoading::set_failure(OptimizationViewLoadingFailure failure) {
  failure_ = failure;
}

const std::shared_ptr<domain::frame::SparseModel>& TrajectoryViewLoading::model() const {
  return model_;
}

void TrajectoryViewLoading::set_model(std::shared_ptr<domain::frame::SparseModel> model) {
  model_ = std::move(model);
}

const geometry::TrajectoryFrameMatchResult& TrajectoryViewLoading::matching() const {
  return matching_;
}

geometry::TrajectoryFrameMatchResult& TrajectoryViewLoading::matching() {
  return matching_;
}

void TrajectoryViewLoading::set_matching(const geometry::TrajectoryFrameMatchResult& matching) {
  matching_ = matching;
}

bool TrajectoryViewLoading::used_depth() const {
  return used_depth_;
}

void TrajectoryViewLoading::set_used_depth(bool used_depth) {
  used_depth_ = used_depth;
}

TrajectoryViewLoadingFailure TrajectoryViewLoading::failure() const {
  return failure_;
}

void TrajectoryViewLoading::set_failure(TrajectoryViewLoadingFailure failure) {
  failure_ = failure;
}

const std::string& TrajectoryViewLoading::failure_message() const {
  return failure_message_;
}

void TrajectoryViewLoading::set_failure_message(const std::string& failure_message) {
  failure_message_ = failure_message;
}

const std::vector<domain::frame::OptimizationView>& ViewLoadingResult::views() const {
  return views_;
}

std::vector<domain::frame::OptimizationView>& ViewLoadingResult::views() {
  return views_;
}

void ViewLoadingResult::set_views(const std::vector<domain::frame::OptimizationView>& views) {
  views_ = views;
}

const std::vector<std::string>& ViewLoadingResult::image_names() const {
  return image_names_;
}

std::vector<std::string>& ViewLoadingResult::image_names() {
  return image_names_;
}

void ViewLoadingResult::set_image_names(const std::vector<std::string>& image_names) {
  image_names_ = image_names;
}

const std::vector<SkippedViewImage>& ViewLoadingResult::skipped_images() const {
  return skipped_images_;
}

std::vector<SkippedViewImage>& ViewLoadingResult::skipped_images() {
  return skipped_images_;
}

void ViewLoadingResult::set_skipped_images(const std::vector<SkippedViewImage>& skipped_images) {
  skipped_images_ = skipped_images;
}

const ImageViewLoading& ViewLoadingResult::image_loading() const {
  return image_loading_;
}

ImageViewLoading& ViewLoadingResult::image_loading() {
  return image_loading_;
}

void ViewLoadingResult::set_image_loading(const ImageViewLoading& image_loading) {
  image_loading_ = image_loading;
}

const std::optional<TrajectoryViewLoading>& ViewLoadingResult::trajectory() const {
  return trajectory_;
}

std::optional<TrajectoryViewLoading>& ViewLoadingResult::trajectory() {
  return trajectory_;
}

void ViewLoadingResult::set_trajectory(const std::optional<TrajectoryViewLoading>& trajectory) {
  trajectory_ = trajectory;
}

}  // namespace phase::core::module
