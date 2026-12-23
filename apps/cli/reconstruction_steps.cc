#include "apps/cli/reconstruction_steps.h"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>

#include "apps/cli/capture_files.h"
#include "apps/cli/sparse_mapper_with_track_recording.h"
#include "apps/library/initialize_splats_use_case.h"
#include "apps/library/optimize_gaussians_use_case.h"
#include "apps/library/solve_poses_use_case.h"
#include "apps/library/structure_from_motion_composer.h"
#include "core/geometry/optimization/optimization_quality_settings_calculator.h"
#include "core/geometry/registration/sparse_world_up_aligner.h"
#include "core/geometry/splatting/gaussian_set_initializer_with_sfm_points.h"
#include "core/geometry/subset_selection/holdout_view_splitter.h"
#include "core/geometry/subset_selection/observed_point_row_calculator.h"
#include "core/geometry/transform/rotation_converter.h"
#include "core/io/path/atomic_file_writer.h"
#include "core/io/path/path_text_converter.h"
#include "core/io/path/text_path_converter.h"
#include "core/io/ply/point_cloud_ply_reader.h"
#include "core/io/ply/splat_ply_writer.h"
#include "core/io/pose_model/pose_model_binary_writer.h"
#include "core/io/pose_model/pose_model_reader.h"
#include "core/module/reconstruction/depth_estimation/depth_surface_point_flow.h"
#include "core/module/reconstruction/depth_estimation/depth_surface_point_set_converter.h"
#include "core/module/reconstruction/depth_estimation/sparse_point_cloud_merge_calculator.h"
#include "core/module/reconstruction/training/gaussian_scene_optimizer.h"
#include "core/module/reconstruction/training/render_quality_evaluator.h"
#include "core/module/reconstruction/view_loading/optimization_view_loader_with_sparse_model.h"
#include "infrastructure/depth/depth_estimator_factory_with_depth_anything.h"
#include "infrastructure/onnx/inference_runtime_with_onnx_runtime.h"
#include "infrastructure/platform/current_platform.h"
#include "infrastructure/progress/progress_reporter_with_stream.h"
#include "infrastructure/splat/training/splat_rasterizer_factory_with_vulkan.h"

namespace phase::apps::cli {

const std::shared_ptr<domain::frame::SparseModel>& SolvedDataset::model() const {
  return model_;
}

void SolvedDataset::set_model(std::shared_ptr<domain::frame::SparseModel> model) {
  model_ = std::move(model);
}

const core::module::ViewLoadingResult& SolvedDataset::loaded() const {
  return loaded_;
}

core::module::ViewLoadingResult& SolvedDataset::loaded() {
  return loaded_;
}

const Eigen::Matrix3f& SolvedDataset::aligned_from_input() const {
  return aligned_from_input_;
}

void SolvedDataset::set_aligned_from_input(const Eigen::Matrix3f& rotation) {
  aligned_from_input_ = rotation;
}

const domain::splat::GaussianSet& TrainedSplats::gaussians() const {
  return gaussians_;
}

void TrainedSplats::set_gaussians(const domain::splat::GaussianSet& gaussians) {
  gaussians_ = gaussians;
}

std::size_t TrainedSplats::holdout_view_count() const {
  return holdout_view_count_;
}

void TrainedSplats::set_holdout_view_count(std::size_t holdout_view_count) {
  holdout_view_count_ = holdout_view_count;
}

double TrainedSplats::holdout_psnr() const {
  return holdout_psnr_;
}

void TrainedSplats::set_holdout_psnr(double holdout_psnr) {
  holdout_psnr_ = holdout_psnr;
}

double TrainedSplats::holdout_ssim() const {
  return holdout_ssim_;
}

void TrainedSplats::set_holdout_ssim(double holdout_ssim) {
  holdout_ssim_ = holdout_ssim;
}

SolvedDataset ReconstructionSteps::SolvePoses(const CliOptions& options,
                                              const std::filesystem::path& directory,
                                              std::shared_ptr<core::cache::ViewImageCache> cache) {
  const auto frames = CaptureFiles::Read(options, *cache);
  const auto images = CaptureFiles::Index(frames, cache);
  const auto image_root = directory / "images";
  if (!options.video().empty()) {
    CaptureFiles::WriteFrames(images,
                              CaptureFiles::FrameDirectory(options, options.output() / "frames"));
  }
  if (options.video().empty() && std::filesystem::exists(image_root) &&
      std::filesystem::equivalent(options.images(), image_root)) {
    throw std::runtime_error("Choose an output directory separate from the input images.");
  }
  core::module::PoseSolveWithSfmOptions sfm_options;
  sfm_options.set_matcher(options.matcher());
  sfm_options.set_camera_model(options.camera_model());
  sfm_options.set_stored_images(images.stored_images());
  domain::sfm::SfmReconstruction tracks;
  sfm_options.set_view_image_cache(cache);
  const library::StructureFromMotionPorts ports = library::StructureFromMotionComposer::Run();
  core::module::PoseSolveWithSfmResult solved = library::SolvePosesUseCase::Run(
      frames.image_names(), sfm_options, ports.feature_extractor(), ports.feature_matcher(),
      std::make_shared<SparseMapperWithTrackRecording>(ports.sparse_mapper(), &tracks),
      std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout, "sfm"),
      {});
  if (solved.is_stopped()) {
    throw std::runtime_error("Pose solving stopped.");
  }
  MatchSolvedModel(*solved.model(), &tracks);
  CaptureFiles::WriteDatasetImages(images, image_root, tracks.image_names());
  const auto relative = image_root.lexically_relative(directory);
  if (!core::io::PoseModelBinaryWriter::Run(tracks, directory / "sfm" / "sparse") ||
      !core::io::AtomicFileWriter::Run(directory / kImageRootFile_,
                                       core::io::PathTextConverter::Generic(relative) + "\n")) {
    throw std::runtime_error("Could not write the pose dataset in '" +
                             core::io::PathTextConverter::Run(directory) + "'.");
  }
  for (const auto& stage : solved.stage_seconds()) {
    std::cout << "  sfm " << stage.first << ": " << stage.second << " s\n";
  }
  std::cout << "  registered " << solved.registration().registered_count() << " of "
            << frames.image_names().size() << " images, "
            << solved.model()->point_positions().rows() << " points\n";
  SolvedDataset dataset;
  dataset.set_model(solved.model());
  dataset.loaded() = std::move(solved.loaded());
  return dataset;
}

void ReconstructionSteps::MatchSolvedModel(const domain::frame::SparseModel& model,
                                           domain::sfm::SfmReconstruction* tracks) {
  const domain::frame::SparseImage& image = model.images().front();
  auto image_id =
      std::find(tracks->image_ids().begin(), tracks->image_ids().end(), image.image_id());
  const std::size_t image_index =
      static_cast<std::size_t>(std::distance(tracks->image_ids().begin(), image_id));
  const Eigen::Matrix3d solved_from_model =
      tracks->rotations_camera_from_world().at(image_index).transpose() *
      core::geometry::RotationConverter::ToMatrix(image.quaternion_camera_from_world());
  for (auto& rotation : tracks->rotations_camera_from_world()) {
    rotation = rotation * solved_from_model;
  }
  tracks->point_positions() = tracks->point_positions() * solved_from_model;
  tracks->point_colors().setZero(tracks->point_positions().rows(), 3);
  for (std::size_t row = 0; row < model.point_ids().size(); ++row) {
    tracks->point_colors().row(static_cast<Eigen::Index>(model.point_ids()[row] - 1)) =
        model.point_colors().row(static_cast<Eigen::Index>(row));
  }
}

SolvedDataset ReconstructionSteps::ReadDataset(const std::filesystem::path& dataset_directory,
                                               std::shared_ptr<core::cache::ViewImageCache> cache) {
  std::error_code error;
  std::filesystem::path sparse;
  for (const std::filesystem::path& candidate :
       {dataset_directory / "sfm" / "sparse", dataset_directory / "sparse" / "0",
        dataset_directory / "sparse", dataset_directory}) {
    if (std::filesystem::is_regular_file(candidate / "images.bin", error) ||
        std::filesystem::is_regular_file(candidate / "images.txt", error)) {
      sparse = candidate;
      break;
    }
  }
  if (sparse.empty()) {
    throw std::runtime_error("No camera poses (images.bin or images.txt) under '" +
                             core::io::PathTextConverter::Run(dataset_directory) + "'.");
  }
  SolvedDataset dataset;
  dataset.set_model(core::io::PoseModelReader::Run(sparse));
  if (dataset.model() == nullptr) {
    throw std::runtime_error("The sparse model in '" + core::io::PathTextConverter::Run(sparse) +
                             "' could not be read.");
  }
  const auto image_root = FindImages(dataset_directory, sparse);
  const auto frames = CaptureFiles::ReadRegistered(image_root, *dataset.model(), *cache);
  const auto images = CaptureFiles::Index(frames, cache);
  core::module::OptimizationViewLoadingOptions view_options;
  view_options.set_stored_images(images.stored_images());
  view_options.set_view_image_cache(std::move(cache));
  dataset.loaded() = core::module::OptimizationViewLoaderWithSparseModel::Run(
      *dataset.model(), view_options,
      std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout, "load"));
  if (dataset.loaded().image_loading().failure() !=
          core::module::OptimizationViewLoadingFailure::kNone ||
      dataset.loaded().views().empty()) {
    throw std::runtime_error(
        "Could not load views from '" + core::io::PathTextConverter::Run(image_root) + "'. " +
        core::module::ViewImportReportCalculator::Run(*dataset.model(), &dataset.loaded())
            .message());
  }
  const auto up =
      core::geometry::SparseWorldUpAligner::Run(&dataset.loaded().views(), dataset.model().get());
  if (up) {
    dataset.set_aligned_from_input(up->aligned_from_solved().cast<float>());
  }
  return dataset;
}

std::shared_ptr<const domain::frame::PointSet> ReconstructionSteps::EstimateDepth(
    const CliOptions& options, const SolvedDataset& dataset,
    std::shared_ptr<core::cache::ViewImageCache> cache) {
  const std::optional<std::filesystem::path> user_cache =
      infrastructure::platform::current::UserCacheDirectoryReader::Run();
  infrastructure::depth::DepthEstimatorFactoryWithDepthAnything factory(
      DepthModelDirectory(options),
      std::make_shared<infrastructure::onnx::InferenceRuntimeWithOnnxRuntime>(),
      user_cache.has_value() ? *user_cache / "phase_reconstruction" / "coreml" / "depth_anything"
                             : std::filesystem::path());
  const core::ports::DepthModel model = factory.Create();
  if (model.estimator() == nullptr) {
    std::cout << "  depth: no Depth Anything 3 model (" << model.reason()
              << "); run scripts/package_depth_model.py or pass --model\n";
    return nullptr;
  }
  core::module::DepthSurfacePointOptions depth_options;
  depth_options.set_point_spacing(options.point_spacing());
  const domain::frame::SparseModel& sparse = *dataset.model();
  std::optional<core::module::DepthSurfacePoints> surface =
      core::module::DepthSurfacePointFlow::Run(
          depth_options, dataset.loaded().views(), sparse.point_positions(),
          core::geometry::ObservedPointRowCalculator::Run(sparse, dataset.loaded().image_names()),
          *model.estimator(), *cache,
          std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout,
                                                                                 "depth"),
          {});
  factory.ReleaseModel();
  if (!surface.has_value()) {
    throw std::runtime_error("Depth estimation stopped.");
  }
  if (surface->fitted_view_count() == 0) {
    std::cout << "  depth: no view could be fitted to the SfM points\n";
    return nullptr;
  }
  std::cout << "  depth: " << surface->fitted_view_count() << " views fitted, "
            << surface->point_cloud()->size() << " points\n";
  return core::module::DepthSurfacePointSetConverter::Run(*surface, dataset.loaded().image_names());
}

domain::splat::GaussianSet ReconstructionSteps::InitializeSplats(
    const CliOptions& options, const SolvedDataset& dataset,
    const domain::geometry::PointCloud* dense, float spacing) {
  library::InitializedSplats initialized = library::InitializeSplatsUseCase::Run(
      *dataset.model(), dense, spacing, options.point_budget());
  if (initialized.dense_point_count().has_value()) {
    std::cout << "  init: " << dataset.model()->point_positions().rows() << " SfM points + "
              << *initialized.dense_point_count() << " dense points\n";
  }
  return std::move(initialized.gaussians());
}

TrainedSplats ReconstructionSteps::OptimizeGaussians(
    const CliOptions& options, const domain::splat::GaussianSet& initial,
    const SolvedDataset& dataset, std::shared_ptr<core::cache::ViewImageCache> cache) {
  infrastructure::splat::SplatRasterizerFactoryWithVulkan rasterizer_factory;
  const std::vector<domain::frame::OptimizationView>& views = dataset.loaded().views();
  std::vector<domain::frame::OptimizationView> training = views;
  std::vector<domain::frame::OptimizationView> holdout;
  if (options.holdout_every_nth() > 0) {
    const core::geometry::HoldoutViewSplit split = core::geometry::HoldoutViewSplitter::Run(
        dataset.loaded().image_names(), views.size(), options.holdout_every_nth());
    if (split.name_split().has_value() && split.name_split()->failure().has_value()) {
      throw std::runtime_error("The holdout split failed; use --holdout 0 or a larger interval.");
    }
    if (!split.holdout_indices().empty()) {
      training.clear();
      for (std::size_t index : split.optimization_indices()) {
        training.push_back(views[index]);
      }
      for (std::size_t index : split.holdout_indices()) {
        holdout.push_back(views[index]);
      }
    }
  }
  const std::shared_ptr<const domain::splat::GaussianSet> gaussians =
      library::OptimizeGaussiansUseCase::Run(
          options.quality(), static_cast<std::size_t>(options.iterations_per_image()), initial,
          training, rasterizer_factory, cache,
          std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout,
                                                                                 "train"),
          {});
  if (gaussians == nullptr) {
    throw std::runtime_error("Training stopped.");
  }
  TrainedSplats trained;
  trained.set_gaussians(*gaussians);
  if (!holdout.empty()) {
    const std::shared_ptr<core::ports::SplatRasterizerBackend> rasterizer =
        rasterizer_factory.Create();
    const std::shared_ptr<core::module::RenderQualityEvaluation> evaluation =
        core::module::RenderQualityEvaluator::Run(trained.gaussians(), holdout, *rasterizer,
                                                  *cache);
    if (evaluation != nullptr && !evaluation->failure().has_value()) {
      trained.set_holdout_view_count(holdout.size());
      trained.set_holdout_psnr(evaluation->mean_peak_signal_to_noise_ratio());
      trained.set_holdout_ssim(evaluation->mean_structural_similarity());
    }
  }
  return trained;
}

void ReconstructionSteps::WriteSplats(const domain::splat::GaussianSet& gaussians,
                                      const std::filesystem::path& path) {
  std::error_code error;
  if (path.has_parent_path()) {
    std::filesystem::create_directories(path.parent_path(), error);
  }
  if (!core::io::SplatPlyWriter::Run(gaussians, path)) {
    throw std::runtime_error("Could not write '" + core::io::PathTextConverter::Run(path) + "'.");
  }
}

std::shared_ptr<domain::geometry::PointCloud> ReconstructionSteps::ReadDensePoints(
    const std::filesystem::path& path, const SolvedDataset& dataset) {
  const std::shared_ptr<domain::geometry::PointCloud> points =
      core::io::PointCloudPlyReader::Run(path);
  if (points == nullptr) {
    throw std::runtime_error("Could not read the points in '" +
                             core::io::PathTextConverter::Run(path) + "'.");
  }
  // External point files share the source cameras' coordinates.
  points->positions() = points->positions() * dataset.aligned_from_input().transpose();
  if (points->has_normals()) {
    points->normals() = points->normals() * dataset.aligned_from_input().transpose();
  }
  return points;
}

std::filesystem::path ReconstructionSteps::DepthModelDirectory(const CliOptions& options) {
  if (!options.model_directory().empty()) {
    return options.model_directory();
  }
  const std::optional<std::filesystem::path> program =
      infrastructure::platform::current::EngineDirectoryReader::Run();
  return program.has_value() ? *program / "models" / "depth_anything" : std::filesystem::path();
}

std::filesystem::path ReconstructionSteps::FindImages(const std::filesystem::path& dataset,
                                                      const std::filesystem::path& sparse) {
  std::ifstream root_file(dataset / kImageRootFile_);
  std::string line;
  if (root_file && std::getline(root_file, line) && !line.empty()) {
    const auto root = core::io::TextPathConverter::Run(line);
    return root.is_absolute() ? root : (dataset / root).lexically_normal();
  }
  std::error_code error;
  for (const std::filesystem::path& candidate :
       {dataset / "images", dataset / "upright", sparse.parent_path() / "images"}) {
    if (std::filesystem::is_directory(candidate, error)) {
      return candidate;
    }
  }
  return dataset / "images";
}

}  // namespace phase::apps::cli
