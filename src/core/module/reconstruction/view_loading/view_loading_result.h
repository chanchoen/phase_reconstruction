#ifndef CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_LOADING_RESULT_H_
#define CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_LOADING_RESULT_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "core/geometry/registration/trajectory_frame_match_calculator.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/sparse_model.h"
#include "domain/frame/view_image_skip_reason.h"

namespace phase::core::module {

using ViewImageSkipReason = domain::frame::ViewImageSkipReason;

class SkippedViewImage {
 public:
  const std::string& name() const;
  void set_name(const std::string& name);
  ViewImageSkipReason reason() const;
  void set_reason(ViewImageSkipReason reason);
  std::uint32_t camera_id() const;
  void set_camera_id(std::uint32_t camera_id);

 private:
  std::string name_;
  ViewImageSkipReason reason_ = ViewImageSkipReason::kMissingFile;
  std::uint32_t camera_id_ = 0;
};

class UndistortedViewCamera {
 public:
  std::uint32_t camera_id() const;
  void set_camera_id(std::uint32_t camera_id);
  const geometry::UndistortedPinholeIntrinsics& intrinsics() const;
  geometry::UndistortedPinholeIntrinsics& intrinsics();
  void set_intrinsics(const geometry::UndistortedPinholeIntrinsics& intrinsics);

 private:
  std::uint32_t camera_id_ = 0;
  geometry::UndistortedPinholeIntrinsics intrinsics_;
};

enum class OptimizationViewLoadingFailure {
  kNone,
  kNegativeMaxLongSide,
};

enum class TrajectoryViewLoadingFailure {
  kNone,
  kInvalidInput,
  kUnusableInput,
  kViewWithoutTarget
};

class ImageViewLoading {
 public:
  const std::vector<UndistortedViewCamera>& undistorted_cameras() const;
  std::vector<UndistortedViewCamera>& undistorted_cameras();
  void set_undistorted_cameras(const std::vector<UndistortedViewCamera>& undistorted_cameras);
  std::size_t undistorted_view_count() const;
  void set_undistorted_view_count(std::size_t undistorted_view_count);
  std::size_t cached_view_count() const;
  void set_cached_view_count(std::size_t cached_view_count);
  OptimizationViewLoadingFailure failure() const;
  void set_failure(OptimizationViewLoadingFailure failure);

 private:
  std::vector<UndistortedViewCamera> undistorted_cameras_;
  std::size_t undistorted_view_count_ = 0;
  std::size_t cached_view_count_ = 0;
  OptimizationViewLoadingFailure failure_ = OptimizationViewLoadingFailure::kNone;
};

class TrajectoryViewLoading {
 public:
  const std::shared_ptr<domain::frame::SparseModel>& model() const;
  void set_model(std::shared_ptr<domain::frame::SparseModel> model);
  const geometry::TrajectoryFrameMatchResult& matching() const;
  geometry::TrajectoryFrameMatchResult& matching();
  void set_matching(const geometry::TrajectoryFrameMatchResult& matching);
  bool used_depth() const;
  void set_used_depth(bool used_depth);
  TrajectoryViewLoadingFailure failure() const;
  void set_failure(TrajectoryViewLoadingFailure failure);
  const std::string& failure_message() const;
  void set_failure_message(const std::string& failure_message);

 private:
  std::shared_ptr<domain::frame::SparseModel> model_;
  geometry::TrajectoryFrameMatchResult matching_;
  bool used_depth_ = false;
  TrajectoryViewLoadingFailure failure_ = TrajectoryViewLoadingFailure::kNone;
  std::string failure_message_;
};

class ViewLoadingResult {
 public:
  const std::vector<domain::frame::OptimizationView>& views() const;
  std::vector<domain::frame::OptimizationView>& views();
  void set_views(const std::vector<domain::frame::OptimizationView>& views);
  const std::vector<std::string>& image_names() const;
  std::vector<std::string>& image_names();
  void set_image_names(const std::vector<std::string>& image_names);
  const std::vector<SkippedViewImage>& skipped_images() const;
  std::vector<SkippedViewImage>& skipped_images();
  void set_skipped_images(const std::vector<SkippedViewImage>& skipped_images);
  const ImageViewLoading& image_loading() const;
  ImageViewLoading& image_loading();
  void set_image_loading(const ImageViewLoading& image_loading);
  const std::optional<TrajectoryViewLoading>& trajectory() const;
  std::optional<TrajectoryViewLoading>& trajectory();
  void set_trajectory(const std::optional<TrajectoryViewLoading>& trajectory);

 private:
  std::vector<domain::frame::OptimizationView> views_;
  std::vector<std::string> image_names_;
  std::vector<SkippedViewImage> skipped_images_;
  ImageViewLoading image_loading_;
  std::optional<TrajectoryViewLoading> trajectory_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_LOADING_RESULT_H_
