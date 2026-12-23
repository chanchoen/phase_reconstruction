#ifndef CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADER_WITH_TRAJECTORY_H_
#define CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADER_WITH_TRAJECTORY_H_

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/registration/trajectory_frame_match_calculator.h"
#include "core/geometry/sampling/sparse_point_calculator_with_depth_back_projection.h"
#include "core/io/arkit/lz4_depth_stream_reader.h"
#include "core/module/reconstruction/view_loading/optimization_view_loader_with_sparse_model.h"
#include "core/module/reconstruction/view_loading/view_loading_result.h"
#include "core/ports/common/null_progress_reporter.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/camera_trajectory.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/sparse_model.h"
#include "domain/geometry/point_cloud.h"

namespace phase::core::module {

enum class TrajectoryInitialPoints { kAuto, kDepth, kViewRays };

class TrajectoryViewLoadingOptions {
 public:
  int max_long_side() const;
  void set_max_long_side(int max_long_side);
  const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
  stored_images() const;
  void set_stored_images(
      const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
          stored_images);
  const std::shared_ptr<ports::ProgressReporter>& progress_reporter() const;
  void set_progress_reporter(std::shared_ptr<ports::ProgressReporter> progress_reporter);
  const geometry::TrajectoryFrameMatchOptions& matching() const;
  geometry::TrajectoryFrameMatchOptions& matching();
  void set_matching(const geometry::TrajectoryFrameMatchOptions& matching);
  const std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics() const;
  std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics();
  void set_intrinsics(const std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics);
  TrajectoryInitialPoints initial_points() const;
  void set_initial_points(TrajectoryInitialPoints initial_points);
  const std::shared_ptr<const std::vector<std::uint8_t>>& depth_stream() const;
  void set_depth_stream(std::shared_ptr<const std::vector<std::uint8_t>> depth_stream);
  const geometry::SparsePointSamplingOptions& sampling() const;
  geometry::SparsePointSamplingOptions& sampling();
  void set_sampling(const geometry::SparsePointSamplingOptions& sampling);

 private:
  int max_long_side_ = OptimizationViewLoadingOptions::kDefaultMaxLongSide_;
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> stored_images_;
  std::shared_ptr<ports::ProgressReporter> progress_reporter_ =
      std::make_shared<ports::NullProgressReporter>();
  geometry::TrajectoryFrameMatchOptions matching_;
  std::optional<domain::frame::TrajectoryIntrinsics> intrinsics_;
  TrajectoryInitialPoints initial_points_ = TrajectoryInitialPoints::kAuto;
  std::shared_ptr<const std::vector<std::uint8_t>> depth_stream_;
  geometry::SparsePointSamplingOptions sampling_;
};

class OptimizationViewLoaderWithTrajectory {
 public:
  static ViewLoadingResult Run(const domain::frame::CameraTrajectory& trajectory,
                               const std::vector<std::string>& image_names,
                               const TrajectoryViewLoadingOptions& options,
                               std::shared_ptr<cache::ViewImageCache> view_image_cache,
                               std::stop_token stop_token = {});

 private:
  struct FrameSize {
    int width = 0;
    int height = 0;
  };

  struct FrameList {
    std::vector<geometry::TrajectoryFrame> frames;
    std::vector<std::string> names;
  };

  struct PosedFrames {
    geometry::TrajectoryFrameMatchResult matching;
    std::vector<std::string> frame_names;
    int width = 0;
    int height = 0;
    std::shared_ptr<domain::frame::SparseModel> model;
    ViewLoadingResult loaded;
  };

  static FrameList ListFrames(const std::vector<std::string>& image_names);
  static std::optional<double> CalculateFrameTime(const std::string& stem);
  static bool IsDecimalText(const std::string& stem);
  static std::optional<double> ParseSeconds(const std::string& stem);
  static std::optional<ViewLoadingResult> PoseFrames(
      const domain::frame::CameraTrajectory& trajectory,
      const TrajectoryViewLoadingOptions& options, FrameList frame_list, PosedFrames* posed);
  static std::optional<FrameSize> StoredFrameSize(const std::string& name,
                                                  const TrajectoryViewLoadingOptions& options);
  static std::optional<ViewLoadingResult> CollectIntrinsics(
      const std::vector<geometry::TrajectoryFrameMatch>& matches,
      const TrajectoryViewLoadingOptions& options, const FrameSize& first,
      std::vector<domain::frame::TrajectoryIntrinsics>* intrinsics);
  static bool IsPrincipalPointOfSize(const domain::frame::TrajectoryIntrinsics& intrinsics,
                                     const FrameSize& size);
  static std::string CalculateResizedFrameMessage(
      const domain::frame::TrajectoryIntrinsics& intrinsics, const FrameSize& size);
  static domain::frame::SparseModel CalculateSparseModel(
      const std::vector<geometry::TrajectoryFrameMatch>& matches,
      const std::vector<domain::frame::TrajectoryIntrinsics>& intrinsics,
      const std::vector<std::string>& frame_names, int width, int height);
  static domain::frame::SparseCamera CalculateSparseCamera(
      std::uint32_t id, const domain::frame::TrajectoryIntrinsics& intrinsics, int width,
      int height);
  static domain::frame::SparseImage CalculateSparseImage(
      std::uint32_t id, const geometry::TrajectoryFrameMatch& match, const std::string& name);
  static ViewLoadingResult LoadViews(const domain::frame::SparseModel& model,
                                     const TrajectoryViewLoadingOptions& options,
                                     std::shared_ptr<cache::ViewImageCache> view_image_cache,
                                     std::stop_token stop_token);
  static std::optional<ViewLoadingResult> FindLoadedViewsFailure(
      const ViewLoadingResult& loaded, const domain::frame::SparseModel& model);
  static ViewLoadingResult CalculateStoppedResult(geometry::TrajectoryFrameMatchResult matching);
  static ViewLoadingResult AttachInitialPoints(const domain::frame::CameraTrajectory& trajectory,
                                               const TrajectoryViewLoadingOptions& options,
                                               cache::ViewImageCache& view_image_cache,
                                               PosedFrames posed);
  static bool UsesDepth(const TrajectoryViewLoadingOptions& options);
  static std::optional<ViewLoadingResult> ReadDepths(
      const domain::frame::CameraTrajectory& trajectory,
      const TrajectoryViewLoadingOptions& options, const PosedFrames& posed,
      io::DepthStreamReadResult* depths);
  static std::vector<std::size_t> CalculateDepthFrames(const PosedFrames& posed);
  static std::optional<ViewLoadingResult> CollectDepthPoints(
      const std::vector<domain::frame::OptimizationView>& views,
      const std::vector<Eigen::MatrixXf>& depths,
      const geometry::SparsePointSamplingOptions& sampling, cache::ViewImageCache& view_image_cache,
      std::vector<domain::geometry::PointCloud>* clouds);
  static void AssignDepths(const std::vector<Eigen::MatrixXf>& depths,
                           std::vector<domain::frame::OptimizationView>* views);
  static std::optional<ViewLoadingResult> CollectViewRayPoints(
      const std::vector<domain::frame::OptimizationView>& views,
      const geometry::SparsePointSamplingOptions& sampling, cache::ViewImageCache& view_image_cache,
      std::vector<domain::geometry::PointCloud>* clouds);
  static domain::geometry::PointCloud CalculateConcatenatedCloud(
      const std::vector<domain::geometry::PointCloud>& clouds);
  static Eigen::Index CalculateTotalPointCount(
      const std::vector<domain::geometry::PointCloud>& clouds);
  static ViewLoadingResult CalculateLoadedResult(PosedFrames posed,
                                                 const domain::geometry::PointCloud& cloud,
                                                 bool use_depth);
  static std::string CalculateNoMatchMessage(const std::vector<geometry::TrajectoryFrame>& frames,
                                             const domain::frame::CameraTrajectory& trajectory);
  static std::optional<domain::frame::TrajectoryIntrinsics> MatchIntrinsics(
      const geometry::TrajectoryFrameMatch& match, const TrajectoryViewLoadingOptions& options);
  static ViewLoadingResult Fail(TrajectoryViewLoadingFailure failure, std::string message);
  static std::optional<ViewLoadingResult> FindDepthPointsFailure(
      const Eigen::MatrixXf& depth, const geometry::SparsePointSamplingOptions& sampling);
  static ViewLoadingResult FailViewRayPoints(const domain::frame::OptimizationView& view,
                                             const geometry::SparsePointSamplingOptions& sampling);
  static ViewLoadingResult FailTarget(const domain::frame::OptimizationView& view);

  static constexpr double kMaxPrincipalPointOffset_ = 0.2;
  static constexpr int kMessagePrecision_ = 15;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_OPTIMIZATION_VIEW_LOADER_WITH_TRAJECTORY_H_
