#include "core/module/reconstruction/view_loading/optimization_view_loader_with_trajectory.h"

#include <cmath>
#include <cstdint>
#include <locale>
#include <map>
#include <sstream>
#include <utility>

#include "core/cache/view_image_cache.h"
#include "core/geometry/sampling/sparse_model_point_calculator.h"
#include "core/geometry/sampling/sparse_point_calculator_with_depth_back_projection.h"
#include "core/geometry/sampling/sparse_point_calculator_with_view_rays.h"
#include "core/geometry/transform/rotation_converter.h"
#include "core/io/arkit/lz4_depth_stream_reader.h"
#include "core/io/image/unreadable_view_image_text_converter.h"
#include "core/io/path/path_text_converter.h"
#include "core/io/path/text_path_converter.h"

namespace phase::core::module {

int TrajectoryViewLoadingOptions::max_long_side() const {
  return max_long_side_;
}

void TrajectoryViewLoadingOptions::set_max_long_side(int max_long_side) {
  max_long_side_ = max_long_side;
}

const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
TrajectoryViewLoadingOptions::stored_images() const {
  return stored_images_;
}

void TrajectoryViewLoadingOptions::set_stored_images(
    const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
        stored_images) {
  stored_images_ = stored_images;
}

const std::shared_ptr<ports::ProgressReporter>& TrajectoryViewLoadingOptions::progress_reporter()
    const {
  return progress_reporter_;
}

void TrajectoryViewLoadingOptions::set_progress_reporter(
    std::shared_ptr<ports::ProgressReporter> progress_reporter) {
  progress_reporter_ = std::move(progress_reporter);
}

const geometry::TrajectoryFrameMatchOptions& TrajectoryViewLoadingOptions::matching() const {
  return matching_;
}

geometry::TrajectoryFrameMatchOptions& TrajectoryViewLoadingOptions::matching() {
  return matching_;
}

void TrajectoryViewLoadingOptions::set_matching(
    const geometry::TrajectoryFrameMatchOptions& matching) {
  matching_ = matching;
}

const std::optional<domain::frame::TrajectoryIntrinsics>& TrajectoryViewLoadingOptions::intrinsics()
    const {
  return intrinsics_;
}

std::optional<domain::frame::TrajectoryIntrinsics>& TrajectoryViewLoadingOptions::intrinsics() {
  return intrinsics_;
}

void TrajectoryViewLoadingOptions::set_intrinsics(
    const std::optional<domain::frame::TrajectoryIntrinsics>& intrinsics) {
  intrinsics_ = intrinsics;
}

TrajectoryInitialPoints TrajectoryViewLoadingOptions::initial_points() const {
  return initial_points_;
}

void TrajectoryViewLoadingOptions::set_initial_points(TrajectoryInitialPoints initial_points) {
  initial_points_ = initial_points;
}

const std::shared_ptr<const std::vector<std::uint8_t>>& TrajectoryViewLoadingOptions::depth_stream()
    const {
  return depth_stream_;
}

void TrajectoryViewLoadingOptions::set_depth_stream(
    std::shared_ptr<const std::vector<std::uint8_t>> depth_stream) {
  depth_stream_ = std::move(depth_stream);
}

const geometry::SparsePointSamplingOptions& TrajectoryViewLoadingOptions::sampling() const {
  return sampling_;
}

geometry::SparsePointSamplingOptions& TrajectoryViewLoadingOptions::sampling() {
  return sampling_;
}

void TrajectoryViewLoadingOptions::set_sampling(
    const geometry::SparsePointSamplingOptions& sampling) {
  sampling_ = sampling;
}

ViewLoadingResult OptimizationViewLoaderWithTrajectory::Run(
    const domain::frame::CameraTrajectory& trajectory, const std::vector<std::string>& image_names,
    const TrajectoryViewLoadingOptions& options,
    std::shared_ptr<cache::ViewImageCache> view_image_cache, std::stop_token stop_token) {
  if (image_names.empty()) {
    return Fail(TrajectoryViewLoadingFailure::kUnusableInput, "There are no frames to pose.");
  }
  PosedFrames posed;
  if (std::optional<ViewLoadingResult> failure =
          PoseFrames(trajectory, options, ListFrames(image_names), &posed)) {
    return std::move(*failure);
  }
  posed.loaded = LoadViews(*posed.model, options, view_image_cache, stop_token);
  if (stop_token.stop_requested()) {
    return CalculateStoppedResult(std::move(posed.matching));
  }
  if (std::optional<ViewLoadingResult> failure =
          FindLoadedViewsFailure(posed.loaded, *posed.model)) {
    return std::move(*failure);
  }
  return AttachInitialPoints(trajectory, options, *view_image_cache, std::move(posed));
}

OptimizationViewLoaderWithTrajectory::FrameList OptimizationViewLoaderWithTrajectory::ListFrames(
    const std::vector<std::string>& image_names) {
  FrameList frame_list;
  frame_list.frames.reserve(image_names.size());
  for (const std::string& name : image_names) {
    const std::string stem = io::PathTextConverter::Run(io::TextPathConverter::Run(name).stem());
    geometry::TrajectoryFrame frame;
    frame.set_name(stem);
    frame.set_timestamp(CalculateFrameTime(stem));
    frame_list.frames.push_back(std::move(frame));
    frame_list.names.push_back(name);
  }
  return frame_list;
}

std::optional<double> OptimizationViewLoaderWithTrajectory::CalculateFrameTime(
    const std::string& stem) {
  if (stem.empty() || !IsDecimalText(stem)) {
    return std::nullopt;
  }
  return ParseSeconds(stem);
}

bool OptimizationViewLoaderWithTrajectory::IsDecimalText(const std::string& stem) {
  for (const char character : stem) {
    if (!((character >= '0' && character <= '9') || character == '.')) {
      return false;
    }
  }
  return true;
}

std::optional<double> OptimizationViewLoaderWithTrajectory::ParseSeconds(const std::string& stem) {
  std::istringstream parser(stem);
  parser.imbue(std::locale::classic());
  double value = 0.0;
  parser >> value;
  if (parser.fail() || !parser.eof() || !std::isfinite(value)) {
    return std::nullopt;
  }
  return value;
}

std::optional<ViewLoadingResult> OptimizationViewLoaderWithTrajectory::PoseFrames(
    const domain::frame::CameraTrajectory& trajectory, const TrajectoryViewLoadingOptions& options,
    FrameList frame_list, PosedFrames* posed) {
  const std::shared_ptr<geometry::TrajectoryFrameMatchResult> matching =
      geometry::TrajectoryFrameMatchCalculator::Run(frame_list.frames, trajectory,
                                                    options.matching());
  if (matching == nullptr) {
    return Fail(TrajectoryViewLoadingFailure::kInvalidInput,
                "The time tolerance must be a non-negative number of seconds.");
  }
  if (matching->matches().empty()) {
    return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
                CalculateNoMatchMessage(frame_list.frames, trajectory));
  }
  const std::size_t first_frame = matching->matches().front().frame_index();
  const std::optional<FrameSize> first = StoredFrameSize(frame_list.names[first_frame], options);
  if (!first.has_value()) {
    return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
                "The frame '" + frame_list.names[first_frame] + "' is not among the images.");
  }
  std::vector<domain::frame::TrajectoryIntrinsics> intrinsics;
  if (std::optional<ViewLoadingResult> failure =
          CollectIntrinsics(matching->matches(), options, *first, &intrinsics)) {
    return failure;
  }
  posed->model = std::make_shared<domain::frame::SparseModel>(CalculateSparseModel(
      matching->matches(), intrinsics, frame_list.names, first->width, first->height));
  posed->matching = std::move(*matching);
  posed->frame_names = std::move(frame_list.names);
  posed->width = first->width;
  posed->height = first->height;
  return std::nullopt;
}

std::optional<OptimizationViewLoaderWithTrajectory::FrameSize>
OptimizationViewLoaderWithTrajectory::StoredFrameSize(const std::string& name,
                                                      const TrajectoryViewLoadingOptions& options) {
  const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>::const_iterator
      stored = options.stored_images().find(name);
  if (stored == options.stored_images().end() || stored->second == nullptr) {
    return std::nullopt;
  }
  FrameSize size;
  size.width = stored->second->decoded_width();
  size.height = stored->second->decoded_height();
  return size;
}

std::optional<ViewLoadingResult> OptimizationViewLoaderWithTrajectory::CollectIntrinsics(
    const std::vector<geometry::TrajectoryFrameMatch>& matches,
    const TrajectoryViewLoadingOptions& options, const FrameSize& first,
    std::vector<domain::frame::TrajectoryIntrinsics>* intrinsics) {
  intrinsics->reserve(matches.size());
  for (const auto& match : matches) {
    const std::optional<domain::frame::TrajectoryIntrinsics> match_intrinsics =
        MatchIntrinsics(match, options);
    if (!match_intrinsics.has_value()) {
      return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
                  "The trajectory has no camera intrinsics; set Focal X/Y and Principal X/Y "
                  "(pixels of the frames' native size).");
    }
    if (!IsPrincipalPointOfSize(*match_intrinsics, first)) {
      return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
                  CalculateResizedFrameMessage(*match_intrinsics, first));
    }
    intrinsics->push_back(*match_intrinsics);
  }
  return std::nullopt;
}

bool OptimizationViewLoaderWithTrajectory::IsPrincipalPointOfSize(
    const domain::frame::TrajectoryIntrinsics& intrinsics, const FrameSize& size) {
  return !(std::abs(intrinsics.cx() / size.width - 0.5) > kMaxPrincipalPointOffset_ ||
           std::abs(intrinsics.cy() / size.height - 0.5) > kMaxPrincipalPointOffset_);
}

std::string OptimizationViewLoaderWithTrajectory::CalculateResizedFrameMessage(
    const domain::frame::TrajectoryIntrinsics& intrinsics, const FrameSize& size) {
  std::ostringstream message;
  message.imbue(std::locale::classic());
  message << "The frames are " << size.width << " x " << size.height
          << " px, but the trajectory's principal point (" << intrinsics.cx() << ", "
          << intrinsics.cy()
          << ") belongs to another image size: the frames appear resized. Use frames at the "
             "video's native size and downscale with Max Long Side.";
  return message.str();
}

domain::frame::SparseModel OptimizationViewLoaderWithTrajectory::CalculateSparseModel(
    const std::vector<geometry::TrajectoryFrameMatch>& matches,
    const std::vector<domain::frame::TrajectoryIntrinsics>& intrinsics,
    const std::vector<std::string>& frame_names, int width, int height) {
  domain::frame::SparseModel model;
  std::map<std::uint32_t, domain::frame::SparseCamera>& cameras = model.cameras();
  std::vector<domain::frame::SparseImage>& images = model.images();
  for (std::size_t index = 0; index < matches.size(); ++index) {
    const geometry::TrajectoryFrameMatch& match = matches[index];
    const std::uint32_t id = static_cast<std::uint32_t>(index + 1);
    cameras.emplace(id, CalculateSparseCamera(id, intrinsics[index], width, height));
    images.push_back(CalculateSparseImage(id, match, frame_names[match.frame_index()]));
  }
  return model;
}

domain::frame::SparseCamera OptimizationViewLoaderWithTrajectory::CalculateSparseCamera(
    std::uint32_t id, const domain::frame::TrajectoryIntrinsics& intrinsics, int width,
    int height) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(id);
  camera.set_model(domain::frame::SparseCameraModel::kPinhole);
  camera.set_width(static_cast<std::uint64_t>(width));
  camera.set_height(static_cast<std::uint64_t>(height));
  camera.set_params({intrinsics.fx(), intrinsics.fy(), intrinsics.cx(), intrinsics.cy()});
  return camera;
}

domain::frame::SparseImage OptimizationViewLoaderWithTrajectory::CalculateSparseImage(
    std::uint32_t id, const geometry::TrajectoryFrameMatch& match, const std::string& name) {
  const Eigen::Matrix3d world_from_camera_rotation =
      match.world_from_camera().topLeftCorner<3, 3>();
  const Eigen::Matrix3d rotation = world_from_camera_rotation.transpose();
  const Eigen::Vector3d translation = -rotation * match.world_from_camera().topRightCorner<3, 1>();
  domain::frame::SparseImage image;
  image.set_image_id(id);
  image.set_camera_id(id);
  image.set_name(name);
  image.set_quaternion_camera_from_world(geometry::RotationConverter::ToQuaternion(rotation));
  image.set_translation_camera_from_world(translation);
  return image;
}

ViewLoadingResult OptimizationViewLoaderWithTrajectory::LoadViews(
    const domain::frame::SparseModel& model, const TrajectoryViewLoadingOptions& options,
    std::shared_ptr<cache::ViewImageCache> view_image_cache, std::stop_token stop_token) {
  OptimizationViewLoadingOptions loading;
  loading.set_max_long_side(options.max_long_side());
  loading.set_view_image_cache(std::move(view_image_cache));
  loading.set_stored_images(options.stored_images());
  return OptimizationViewLoaderWithSparseModel::Run(model, loading, options.progress_reporter(),
                                                    stop_token);
}

std::optional<ViewLoadingResult> OptimizationViewLoaderWithTrajectory::FindLoadedViewsFailure(
    const ViewLoadingResult& loaded, const domain::frame::SparseModel& model) {
  if (loaded.image_loading().failure() != OptimizationViewLoadingFailure::kNone) {
    return Fail(TrajectoryViewLoadingFailure::kInvalidInput,
                "The maximum view image size must not be negative.");
  }
  if (loaded.views().empty()) {
    return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
                "None of the " + std::to_string(model.images().size()) +
                    " posed frames could be loaded from the images.");
  }
  return std::nullopt;
}

ViewLoadingResult OptimizationViewLoaderWithTrajectory::CalculateStoppedResult(
    geometry::TrajectoryFrameMatchResult matching) {
  ViewLoadingResult result;
  result.trajectory().emplace();
  result.trajectory()->matching() = std::move(matching);
  return result;
}

ViewLoadingResult OptimizationViewLoaderWithTrajectory::AttachInitialPoints(
    const domain::frame::CameraTrajectory& trajectory, const TrajectoryViewLoadingOptions& options,
    cache::ViewImageCache& view_image_cache, PosedFrames posed) {
  const bool use_depth = UsesDepth(options);
  if (use_depth && options.depth_stream() == nullptr) {
    return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
                "Initial Points is Depth, but the capture has no depth stream; add the capture "
                "again with its depth stream (depth.bin) or set Initial Points to View Rays.");
  }
  std::vector<domain::geometry::PointCloud> clouds;
  if (options.depth_stream() != nullptr) {
    io::DepthStreamReadResult depths;
    if (std::optional<ViewLoadingResult> failure =
            ReadDepths(trajectory, options, posed, &depths)) {
      return std::move(*failure);
    }
    if (use_depth) {
      if (std::optional<ViewLoadingResult> failure =
              CollectDepthPoints(posed.loaded.views(), depths.depths(), options.sampling(),
                                 view_image_cache, &clouds)) {
        return std::move(*failure);
      }
    }
    AssignDepths(depths.depths(), &posed.loaded.views());
  }
  if (!use_depth) {
    if (std::optional<ViewLoadingResult> failure = CollectViewRayPoints(
            posed.loaded.views(), options.sampling(), view_image_cache, &clouds)) {
      return std::move(*failure);
    }
  }
  const domain::geometry::PointCloud cloud = CalculateConcatenatedCloud(clouds);
  if (cloud.size() == 0) {
    return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
                "No initial point lies within the depth range; check Min Depth and Max Depth.");
  }
  return CalculateLoadedResult(std::move(posed), cloud, use_depth);
}

bool OptimizationViewLoaderWithTrajectory::UsesDepth(const TrajectoryViewLoadingOptions& options) {
  return options.initial_points() == TrajectoryInitialPoints::kDepth ||
         (options.initial_points() == TrajectoryInitialPoints::kAuto &&
          options.depth_stream() != nullptr);
}

std::optional<ViewLoadingResult> OptimizationViewLoaderWithTrajectory::ReadDepths(
    const domain::frame::CameraTrajectory& trajectory, const TrajectoryViewLoadingOptions& options,
    const PosedFrames& posed, io::DepthStreamReadResult* depths) {
  *depths = io::Lz4DepthStreamReader::Run(
      *options.depth_stream(), CalculateDepthFrames(posed),
      static_cast<double>(posed.width) / static_cast<double>(posed.height));
  if (depths->frame_count() != trajectory.samples().size()) {
    return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
                "The depth stream has " + std::to_string(depths->frame_count()) +
                    " frames but the trajectory has " +
                    std::to_string(trajectory.samples().size()) +
                    " poses; they must correspond one to one.");
  }
  return std::nullopt;
}

std::vector<std::size_t> OptimizationViewLoaderWithTrajectory::CalculateDepthFrames(
    const PosedFrames& posed) {
  const std::vector<geometry::TrajectoryFrameMatch>& matches = posed.matching.matches();
  std::map<std::string, std::size_t> match_by_name;
  for (std::size_t index = 0; index < matches.size(); ++index) {
    match_by_name.emplace(posed.frame_names[matches[index].frame_index()], index);
  }
  std::vector<std::size_t> depth_frames;
  for (const auto& name : posed.loaded.image_names()) {
    depth_frames.push_back(matches[match_by_name.at(name)].nearest_sample());
  }
  return depth_frames;
}

std::optional<ViewLoadingResult> OptimizationViewLoaderWithTrajectory::CollectDepthPoints(
    const std::vector<domain::frame::OptimizationView>& views,
    const std::vector<Eigen::MatrixXf>& depths,
    const geometry::SparsePointSamplingOptions& sampling, cache::ViewImageCache& view_image_cache,
    std::vector<domain::geometry::PointCloud>* clouds) {
  for (std::size_t index = 0; index < views.size(); ++index) {
    const domain::frame::OptimizationView& view = views[index];
    const std::optional<domain::frame::RenderedImage> target = view_image_cache.Target(view);
    if (!target.has_value()) {
      std::optional<ViewLoadingResult> failure = FindDepthPointsFailure(depths[index], sampling);
      return failure.has_value() ? std::move(*failure) : FailTarget(view);
    }
    const std::shared_ptr<domain::geometry::PointCloud> points =
        geometry::SparsePointCalculatorWithDepthBackProjection::Run(view.camera(), *target,
                                                                    depths[index], sampling);
    if (points == nullptr) {
      std::optional<ViewLoadingResult> failure = FindDepthPointsFailure(depths[index], sampling);
      return failure.has_value() ? std::move(*failure)
                                 : Fail(TrajectoryViewLoadingFailure::kInvalidInput,
                                        "The depth image does not have the view's aspect ratio.");
    }
    clouds->push_back(*points);
  }
  return std::nullopt;
}

void OptimizationViewLoaderWithTrajectory::AssignDepths(
    const std::vector<Eigen::MatrixXf>& depths,
    std::vector<domain::frame::OptimizationView>* views) {
  for (std::size_t index = 0; index < views->size(); ++index) {
    (*views)[index].set_depth(depths[index]);
  }
}

std::optional<ViewLoadingResult> OptimizationViewLoaderWithTrajectory::CollectViewRayPoints(
    const std::vector<domain::frame::OptimizationView>& views,
    const geometry::SparsePointSamplingOptions& sampling, cache::ViewImageCache& view_image_cache,
    std::vector<domain::geometry::PointCloud>* clouds) {
  for (std::size_t index = 0; index < views.size(); ++index) {
    const domain::frame::OptimizationView& view = views[index];
    const std::optional<domain::frame::RenderedImage> target = view_image_cache.Target(view);
    const std::shared_ptr<domain::geometry::PointCloud> points =
        target.has_value()
            ? geometry::SparsePointCalculatorWithViewRays::Run(
                  view.camera(), *target, static_cast<std::uint32_t>(index), sampling)
            : nullptr;
    if (points == nullptr) {
      return FailViewRayPoints(view, sampling);
    }
    clouds->push_back(*points);
  }
  return std::nullopt;
}

domain::geometry::PointCloud OptimizationViewLoaderWithTrajectory::CalculateConcatenatedCloud(
    const std::vector<domain::geometry::PointCloud>& clouds) {
  const Eigen::Index count = CalculateTotalPointCount(clouds);
  domain::geometry::PointCloud cloud;
  cloud.positions().resize(count, 3);
  cloud.colors().resize(count, 3);
  Eigen::Index offset = 0;
  for (const auto& part : clouds) {
    const Eigen::Index rows = part.positions().rows();
    cloud.positions().middleRows(offset, rows) = part.positions();
    cloud.colors().middleRows(offset, rows) = part.colors();
    offset += rows;
  }
  return cloud;
}

Eigen::Index OptimizationViewLoaderWithTrajectory::CalculateTotalPointCount(
    const std::vector<domain::geometry::PointCloud>& clouds) {
  Eigen::Index count = 0;
  for (const auto& cloud : clouds) {
    count += cloud.positions().rows();
  }
  return count;
}

ViewLoadingResult OptimizationViewLoaderWithTrajectory::CalculateLoadedResult(
    PosedFrames posed, const domain::geometry::PointCloud& cloud, bool use_depth) {
  geometry::SparseModelPointCalculator::Run(cloud, posed.model.get());
  ViewLoadingResult result;
  result.views() = std::move(posed.loaded.views());
  result.image_names() = std::move(posed.loaded.image_names());
  result.skipped_images() = std::move(posed.loaded.skipped_images());
  result.image_loading() = std::move(posed.loaded.image_loading());
  result.trajectory().emplace();
  result.trajectory()->matching() = std::move(posed.matching);
  result.trajectory()->set_model(std::move(posed.model));
  result.trajectory()->set_used_depth(use_depth);
  return result;
}

std::string OptimizationViewLoaderWithTrajectory::CalculateNoMatchMessage(
    const std::vector<geometry::TrajectoryFrame>& frames,
    const domain::frame::CameraTrajectory& trajectory) {
  std::ostringstream message;
  message.imbue(std::locale::classic());
  message.precision(kMessagePrecision_);
  message << "None of the " << frames.size()
          << " frames matches a pose of the trajectory (first frame '" << frames.front().name()
          << "'";
  if (frames.front().timestamp().has_value()) {
    message << " at " << *frames.front().timestamp() << " s";
  }
  const std::vector<domain::frame::TrajectorySample>& samples = trajectory.samples();
  message << "; the trajectory has " << samples.size() << " poses";
  if (!samples.front().name().empty()) {
    message << " named '" << samples.front().name() << "' to '" << samples.back().name() << "'";
  }
  message << " from " << samples.front().time_s() << " s to " << samples.back().time_s()
          << " s). Keep the frame names of the video (frame_<index>), or set Time Offset to move "
             "the frame times onto the trajectory's clock.";
  return message.str();
}

std::optional<domain::frame::TrajectoryIntrinsics>
OptimizationViewLoaderWithTrajectory::MatchIntrinsics(const geometry::TrajectoryFrameMatch& match,
                                                      const TrajectoryViewLoadingOptions& options) {
  if (match.intrinsics().has_value()) {
    return match.intrinsics();
  }
  if (options.intrinsics().has_value() && options.intrinsics()->fx() > 0.0 &&
      options.intrinsics()->fy() > 0.0) {
    return options.intrinsics();
  }
  return std::nullopt;
}

ViewLoadingResult OptimizationViewLoaderWithTrajectory::Fail(TrajectoryViewLoadingFailure failure,
                                                             std::string message) {
  ViewLoadingResult result;
  result.trajectory().emplace();
  result.trajectory()->set_failure(failure);
  result.trajectory()->set_failure_message(message);
  return result;
}

std::optional<ViewLoadingResult> OptimizationViewLoaderWithTrajectory::FindDepthPointsFailure(
    const Eigen::MatrixXf& depth, const geometry::SparsePointSamplingOptions& sampling) {
  if (depth.size() == 0) {
    return Fail(TrajectoryViewLoadingFailure::kInvalidInput, "The depth image is empty.");
  }
  if (sampling.points_per_view() < 1 || !(sampling.min_depth() >= 0.0f) ||
      !(sampling.max_depth() > sampling.min_depth())) {
    return Fail(TrajectoryViewLoadingFailure::kInvalidInput,
                "Initial points need at least one point per view and 0 <= Min Depth < Max Depth.");
  }
  return std::nullopt;
}

ViewLoadingResult OptimizationViewLoaderWithTrajectory::FailViewRayPoints(
    const domain::frame::OptimizationView& view,
    const geometry::SparsePointSamplingOptions& sampling) {
  if (!view.camera().IsValid()) {
    return Fail(TrajectoryViewLoadingFailure::kInvalidInput, "The view camera is not valid.");
  }
  if (sampling.points_per_view() < 1 || !(sampling.min_depth() > 0.0f) ||
      !(sampling.max_depth() > sampling.min_depth())) {
    return Fail(TrajectoryViewLoadingFailure::kInvalidInput,
                "Initial points need at least one point per view and 0 < Min Depth < Max Depth.");
  }
  return FailTarget(view);
}

ViewLoadingResult OptimizationViewLoaderWithTrajectory::FailTarget(
    const domain::frame::OptimizationView& view) {
  const std::shared_ptr<const domain::frame::ViewImageSource>& source = view.image().source();
  if (source == nullptr) {
    return Fail(TrajectoryViewLoadingFailure::kViewWithoutTarget, "The view has no target image.");
  }
  return Fail(TrajectoryViewLoadingFailure::kUnusableInput,
              io::UnreadableViewImageTextConverter::Run(*source));
}

}  // namespace phase::core::module
