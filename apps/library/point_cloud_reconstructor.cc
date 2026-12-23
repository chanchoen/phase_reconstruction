#include "phase/point_cloud_reconstructor.h"

#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

#include "apps/library/pose_solver.h"
#include "apps/library/video_frame_reader.h"
#include "core/cache/view_image_cache.h"
#include "core/geometry/subset_selection/observed_point_row_calculator.h"
#include "core/io/image/image_file_lister.h"
#include "core/io/path/path_text_converter.h"
#include "core/module/input/stored_image_folder_reader.h"
#include "core/module/reconstruction/depth_estimation/depth_surface_point_flow.h"
#include "domain/frame/capture_set.h"
#include "domain/frame/stored_image_size_policy.h"
#include "domain/geometry/point_cloud.h"
#include "infrastructure/depth/depth_estimator_factory_with_depth_anything.h"
#include "infrastructure/onnx/inference_runtime_with_onnx_runtime.h"

namespace phase {
namespace {

using Stage = PointCloudReconstructionStage;
using Frames = std::optional<domain::frame::CaptureSet>;

constexpr const char* kDepthModelFolder = "depth_anything";
constexpr double kVideoFramesPerSecond = 10.0;

class StageProgressReporter final : public core::ports::ProgressReporter {
 public:
  StageProgressReporter(PointCloudReconstructionObserver* observer, Stage stage)
      : observer_(observer), stage_(stage) {}

  void Report(float fraction) override { observer_->OnProgress(stage_, fraction); }

 private:
  PointCloudReconstructionObserver* observer_;
  Stage stage_;
};

infrastructure::depth::DepthEstimatorFactoryWithDepthAnything DepthFactory(
    const std::filesystem::path& directory) {
  return infrastructure::depth::DepthEstimatorFactoryWithDepthAnything(
      directory, std::make_shared<infrastructure::onnx::InferenceRuntimeWithOnnxRuntime>());
}

// Before the poses are solved: they take minutes and are of no use without the model.
void RequireDepthModel(const std::filesystem::path& directory) {
  if (DepthFactory(directory).ModelIdentity().empty()) {
    throw std::runtime_error("The depth model in '" + core::io::PathTextConverter::Run(directory) +
                             "' is missing or damaged.");
  }
}

// Sequential matching needs the capture order, and a file dialog gives any order.
std::vector<std::filesystem::path> SortInCaptureOrder(
    const std::vector<std::filesystem::path>& photo_paths) {
  std::map<std::filesystem::path, std::set<std::filesystem::path>> folder_to_names;
  for (const auto& path : photo_paths) {
    folder_to_names[path.parent_path()].insert(path.filename());
  }
  std::vector<std::filesystem::path> sorted;
  for (const auto& [folder, names] : folder_to_names) {
    std::error_code error;
    if (!std::filesystem::is_directory(folder, error)) {
      continue;
    }
    for (const auto& path : core::io::ImageFileLister::Run(folder)) {
      if (names.contains(path.filename())) {
        sorted.push_back(path);
      }
    }
  }
  return sorted;
}

Frames ReadPhotos(const std::vector<std::filesystem::path>& photo_paths,
                  core::cache::ViewImageCache& cache, PointCloudReconstructionObserver& observer,
                  std::stop_token stop_token) {
  const auto paths = SortInCaptureOrder(photo_paths);
  const auto folder = core::module::StoredImageFolderReader::Run(
      paths, cache, std::make_shared<StageProgressReporter>(&observer, Stage::kReadPhotos),
      stop_token);
  if (folder.is_stopped()) {
    return std::nullopt;
  }
  domain::frame::CaptureSet frames;
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  for (std::size_t i = 0; i < paths.size(); ++i) {
    if (folder.sources()[i] == nullptr) {
      continue;
    }
    // Photos of two folders can share a file name.
    frames.image_names().push_back(std::to_string(i) + "_" +
                                   core::io::PathTextConverter::Run(paths[i].filename()));
    sources.push_back(folder.sources()[i]);
  }
  frames.SetImageSources(sources);
  if (sources.size() < photo_paths.size()) {
    observer.OnUnreadablePhotos(photo_paths.size() - sources.size(), photo_paths.size());
  }
  return frames;
}

Frames DecodeVideo(const std::filesystem::path& video_path, core::cache::ViewImageCache& cache,
                   PointCloudReconstructionObserver& observer, std::stop_token stop_token) {
  core::module::VideoKeyframeRequest request;
  request.set_video_path(video_path);
  request.decoding().set_frames_per_second(kVideoFramesPerSecond);
  request.decoding().set_max_long_side(domain::frame::StoredImageSizePolicy::kMaxLongSide_);
  return apps::library::VideoFrameReader::Run(
      request, cache, std::make_shared<StageProgressReporter>(&observer, Stage::kDecodeVideo),
      stop_token);
}

core::module::PoseSolveWithSfmResult SolvePoses(const domain::frame::CaptureSet& frames,
                                                std::shared_ptr<core::cache::ViewImageCache> cache,
                                                PointCloudReconstructionObserver& observer,
                                                std::stop_token stop_token) {
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  for (std::size_t i = 0; i < frames.views().size(); ++i) {
    sources.emplace(frames.image_names()[i], frames.views()[i].image().source());
  }
  core::module::PoseSolveWithSfmOptions options;
  options.set_stored_images(sources);
  options.set_view_image_cache(std::move(cache));
  return apps::library::PoseSolver::Run(
      frames.image_names(), options,
      std::make_shared<StageProgressReporter>(&observer, Stage::kSolvePoses), stop_token);
}

std::shared_ptr<const domain::geometry::PointCloud> EstimateDepth(
    const std::filesystem::path& model_directory,
    const core::module::PoseSolveWithSfmResult& solved, core::cache::ViewImageCache& cache,
    PointCloudReconstructionObserver& observer, std::stop_token stop_token) {
  auto factory = DepthFactory(model_directory);
  const core::ports::DepthModel model = factory.Create();
  if (model.estimator() == nullptr) {
    throw std::runtime_error("The depth model could not be loaded: " + model.reason());
  }
  const auto surface = core::module::DepthSurfacePointFlow::Run(
      core::module::DepthSurfacePointOptions(), solved.loaded().views(),
      solved.model()->point_positions(),
      core::geometry::ObservedPointRowCalculator::Run(*solved.model(),
                                                      solved.loaded().image_names()),
      *model.estimator(), cache,
      std::make_shared<StageProgressReporter>(&observer, Stage::kEstimateDepth), stop_token);
  if (!surface.has_value() || stop_token.stop_requested()) {
    return nullptr;
  }
  if (surface->fitted_view_count() == 0 || surface->point_cloud()->size() == 0) {
    throw std::runtime_error("No surface could be estimated from the images.");
  }
  return surface->point_cloud();
}

std::shared_ptr<const ReconstructedPointCloud> Reconstruct(
    const Frames& frames, const std::filesystem::path& model_directory,
    std::shared_ptr<core::cache::ViewImageCache> cache, PointCloudReconstructionObserver& observer,
    std::stop_token stop_token) {
  if (!frames.has_value() || stop_token.stop_requested()) {
    return nullptr;
  }
  const auto solved = SolvePoses(*frames, cache, observer, stop_token);
  if (solved.is_stopped() || stop_token.stop_requested()) {
    return nullptr;
  }
  observer.OnRegisteredImages(solved.registration().registered_count(),
                              frames->image_names().size());
  const auto surface = EstimateDepth(model_directory, solved, *cache, observer, stop_token);
  if (surface == nullptr) {
    return nullptr;
  }
  std::vector<float> positions;
  std::vector<std::uint8_t> colors;
  positions.reserve(static_cast<std::size_t>(surface->positions().size()));
  colors.reserve(static_cast<std::size_t>(surface->colors().size()));
  for (Eigen::Index row = 0; row < surface->size(); ++row) {
    for (Eigen::Index column = 0; column < 3; ++column) {
      positions.push_back(surface->positions()(row, column));
      colors.push_back(surface->colors()(row, column));
    }
  }
  return std::make_shared<ReconstructedPointCloud>(std::move(positions), std::move(colors));
}

}  // namespace

ReconstructedPointCloud::ReconstructedPointCloud(std::vector<float> positions,
                                                 std::vector<std::uint8_t> colors)
    : positions_(std::move(positions)), colors_(std::move(colors)) {}

const std::vector<float>& ReconstructedPointCloud::positions() const {
  return positions_;
}

const std::vector<std::uint8_t>& ReconstructedPointCloud::colors() const {
  return colors_;
}

PointCloudReconstructor::PointCloudReconstructor(const std::filesystem::path& models_directory)
    : depth_model_directory_(models_directory / kDepthModelFolder) {}

std::shared_ptr<const ReconstructedPointCloud> PointCloudReconstructor::RunWithPhotos(
    const std::vector<std::filesystem::path>& photo_paths,
    PointCloudReconstructionObserver& observer, std::stop_token stop_token) const {
  RequireDepthModel(depth_model_directory_);
  const auto cache = std::make_shared<core::cache::ViewImageCache>();
  return Reconstruct(ReadPhotos(photo_paths, *cache, observer, stop_token), depth_model_directory_,
                     cache, observer, stop_token);
}

std::shared_ptr<const ReconstructedPointCloud> PointCloudReconstructor::RunWithVideo(
    const std::filesystem::path& video_path, PointCloudReconstructionObserver& observer,
    std::stop_token stop_token) const {
  RequireDepthModel(depth_model_directory_);
  const auto cache = std::make_shared<core::cache::ViewImageCache>();
  return Reconstruct(DecodeVideo(video_path, *cache, observer, stop_token), depth_model_directory_,
                     cache, observer, stop_token);
}

}  // namespace phase
