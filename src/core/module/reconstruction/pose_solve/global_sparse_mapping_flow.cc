#include "core/module/reconstruction/pose_solve/global_sparse_mapping_flow.h"

#include <algorithm>
#include <random>
#include <utility>

#include "core/geometry/structure_from_motion/observation_filter_calculator.h"
#include "core/geometry/structure_from_motion/track_calculator.h"
#include "core/geometry/structure_from_motion/track_error_calculator.h"
#include "core/geometry/structure_from_motion/view_graph_focal_length_calculator.h"
#include "core/geometry/structure_from_motion/view_graph_relative_pose_calculator.h"
#include "core/io/pose_model/pose_model_binary_writer.h"

namespace phase::core::module {

domain::sfm::SparseMappingResult GlobalSparseMappingFlow::Run(
    ports::GlobalPositioningSolver& positioning, ports::BundleAdjustmentSolver& adjustment,
    const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory,
    std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token) {
  GlobalSparseMappingFlow flow(positioning, adjustment, std::move(progress_reporter), stop_token);
  return flow.Map(view_graph, model_directory);
}

GlobalSparseMappingFlow::GlobalSparseMappingFlow(
    ports::GlobalPositioningSolver& positioning, ports::BundleAdjustmentSolver& adjustment,
    std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token)
    : positioning_(positioning),
      adjustment_(adjustment),
      progress_reporter_(std::move(progress_reporter)),
      stop_token_(stop_token),
      stages_(result_.stage_seconds()) {}

domain::sfm::SparseMappingResult GlobalSparseMappingFlow::Map(
    const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory) {
  progress_reporter_->Report(0.0f);
  domain::sfm::ViewGraph graph = view_graph;
  result_.set_input_image_count(graph.images().size());
  const std::optional<geometry::ViewGraphRotations> rotations = EstimateRotations(&graph);
  if (!rotations.has_value()) {
    return stop_token_.stop_requested()
               ? Stop()
               : Fail(domain::sfm::SparseMappingFailure::kNoConnectedImages);
  }
  const domain::sfm::TrackSet tracks =
      geometry::TrackCalculator::Run(graph, rotations->is_valid_pair(), rotations->is_registered());
  FinishStage("tracks", kTrackEnd_);
  domain::sfm::SfmReconstruction reconstruction = Assemble(graph, *rotations, tracks);
  if (!PositionCameras(&reconstruction) || !AdjustBundles(&reconstruction)) {
    return stop_token_.stop_requested()
               ? Stop()
               : Fail(domain::sfm::SparseMappingFailure::kNoConnectedImages);
  }
  std::optional<domain::sfm::SfmReconstruction> filtered = FilterByFinalThresholds(reconstruction);
  if (!filtered) {
    return Fail(domain::sfm::SparseMappingFailure::kNoConnectedImages);
  }
  reconstruction = std::move(*filtered);
  std::optional<Eigen::VectorXd> point_errors = geometry::TrackErrorCalculator::Run(reconstruction);
  if (!point_errors) {
    return Fail(domain::sfm::SparseMappingFailure::kNoConnectedImages);
  }
  reconstruction.point_errors() = std::move(*point_errors);
  if (!model_directory.empty() &&
      !io::PoseModelBinaryWriter::Run(reconstruction, model_directory)) {
    return Fail(domain::sfm::SparseMappingFailure::kUnwritableModel);
  }
  result_.reconstruction() = std::move(reconstruction);
  FinishStage("model", 1.0f);
  return std::move(result_);
}

std::optional<geometry::ViewGraphRotations> GlobalSparseMappingFlow::EstimateRotations(
    domain::sfm::ViewGraph* graph) {
  graph->cameras() = geometry::ViewGraphFocalLengthCalculator::Run(*graph);
  FinishStage("focal length", kFocalLengthEnd_);
  if (stop_token_.stop_requested()) {
    return std::nullopt;
  }
  graph->pairs() = geometry::ViewGraphRelativePoseCalculator::Run(*graph);
  FinishStage("relative pose", kRelativePoseEnd_);
  if (stop_token_.stop_requested()) {
    return std::nullopt;
  }
  geometry::ViewGraphRotations rotations = geometry::ViewGraphRotationCalculator::Run(*graph);
  FinishStage("rotation averaging", kRotationEnd_);
  const std::vector<std::uint8_t>& is_registered = rotations.is_registered();
  if (stop_token_.stop_requested() ||
      static_cast<std::size_t>(std::count(is_registered.begin(), is_registered.end(), 1)) <
          ports::SparseMapper::kMinImageCount_) {
    return std::nullopt;
  }
  return rotations;
}

domain::sfm::SfmReconstruction GlobalSparseMappingFlow::Assemble(
    const domain::sfm::ViewGraph& graph, const geometry::ViewGraphRotations& rotations,
    const domain::sfm::TrackSet& tracks) {
  domain::sfm::SfmReconstruction reconstruction;
  reconstruction.cameras() = graph.cameras();
  for (const auto& image : graph.images()) {
    reconstruction.image_ids().push_back(image.image_id());
    reconstruction.image_names().push_back(image.name());
    reconstruction.image_camera_indices().push_back(
        static_cast<std::uint32_t>(image.camera_index()));
  }
  reconstruction.is_registered() = rotations.is_registered();
  reconstruction.rotations_camera_from_world() = rotations.rotations_camera_from_world();
  reconstruction.translations_camera_from_world().setZero(
      static_cast<Eigen::Index>(graph.images().size()), 3);
  reconstruction.point_positions().setZero(static_cast<Eigen::Index>(tracks.TrackCount()), 3);
  reconstruction.tracks() = tracks;
  ScatterStartPositions(&reconstruction);
  return reconstruction;
}

void GlobalSparseMappingFlow::ScatterStartPositions(
    domain::sfm::SfmReconstruction* reconstruction) {
  std::mt19937 generator(kStartSeed_);
  std::uniform_real_distribution<double> coordinate(-kStartHalfExtent_, kStartHalfExtent_);
  Eigen::Matrix<double, Eigen::Dynamic, 3>& translations =
      reconstruction->translations_camera_from_world();
  translations.resize(static_cast<Eigen::Index>(reconstruction->ImageCount()), 3);
  for (std::size_t image = 0; image < reconstruction->ImageCount(); ++image) {
    const Eigen::Vector3d center(coordinate(generator), coordinate(generator),
                                 coordinate(generator));
    translations.row(static_cast<Eigen::Index>(image)) =
        (-reconstruction->rotations_camera_from_world()[image] * center).transpose();
  }
  Eigen::Matrix<double, Eigen::Dynamic, 3>& points = reconstruction->point_positions();
  points.resize(static_cast<Eigen::Index>(reconstruction->tracks().TrackCount()), 3);
  for (Eigen::Index point = 0; point < points.rows(); ++point) {
    points.row(point) =
        Eigen::RowVector3d(coordinate(generator), coordinate(generator), coordinate(generator));
  }
}

bool GlobalSparseMappingFlow::PositionCameras(domain::sfm::SfmReconstruction* reconstruction) {
  domain::sfm::OptimizedReconstruction positioned = positioning_.Run(*reconstruction, stop_token_);
  if (positioned.is_stopped()) {
    return false;
  }
  std::optional<domain::sfm::SfmReconstruction> filtered =
      FilterByAngle(positioned.reconstruction());
  if (!filtered) {
    return false;
  }
  *reconstruction = std::move(*filtered);
  FinishStage("global positioning", kPositioningEnd_);
  return true;
}

bool GlobalSparseMappingFlow::AdjustBundles(domain::sfm::SfmReconstruction* reconstruction) {
  bool is_changed = true;
  for (int round = 0; round < kAdjustmentRoundCount_; ++round) {
    if (is_changed) {
      domain::sfm::OptimizedReconstruction adjusted = adjustment_.Run(*reconstruction, stop_token_);
      if (adjusted.is_stopped()) {
        return false;
      }
      *reconstruction = std::move(adjusted.reconstruction());
    }
    const std::size_t observation_count = reconstruction->tracks().ObservationCount();
    std::optional<domain::sfm::SfmReconstruction> filtered = FilterByReprojection(
        *reconstruction, kMaxNormalizedError_ * std::max(1, kAdjustmentRoundCount_ - round));
    if (!filtered) {
      return false;
    }
    *reconstruction = std::move(*filtered);
    is_changed =
        static_cast<double>(observation_count - reconstruction->tracks().ObservationCount()) >
        kMinFilteredFraction_ * static_cast<double>(observation_count);
    FinishStage("bundle adjustment", kPositioningEnd_ + (kAdjustmentEnd_ - kPositioningEnd_) *
                                                            static_cast<float>(round + 1) /
                                                            kAdjustmentRoundCount_);
  }
  return true;
}

std::optional<domain::sfm::SfmReconstruction> GlobalSparseMappingFlow::FilterByAngle(
    const domain::sfm::SfmReconstruction& reconstruction) {
  geometry::ObservationFilterOptions options;
  options.set_max_angle_degrees(kMaxAngleDegrees_);
  return geometry::ObservationFilterCalculator::Run(reconstruction, options);
}

std::optional<domain::sfm::SfmReconstruction> GlobalSparseMappingFlow::FilterByReprojection(
    const domain::sfm::SfmReconstruction& reconstruction, double max_normalized_error) {
  geometry::ObservationFilterOptions options;
  options.set_max_normalized_error(max_normalized_error);
  return geometry::ObservationFilterCalculator::Run(reconstruction, options);
}

std::optional<domain::sfm::SfmReconstruction> GlobalSparseMappingFlow::FilterByFinalThresholds(
    const domain::sfm::SfmReconstruction& reconstruction) {
  geometry::ObservationFilterOptions options;
  options.set_max_normalized_error(kMaxNormalizedError_);
  options.set_min_triangulation_angle_degrees(kMinTriangulationAngleDegrees_);
  options.set_min_image_observation_count(kMinImageObservationCount_);
  return geometry::ObservationFilterCalculator::Run(reconstruction, options);
}

void GlobalSparseMappingFlow::FinishStage(const std::string& name, float end_fraction) {
  stages_.Finish(name);
  progress_reporter_->Report(end_fraction);
}

domain::sfm::SparseMappingResult GlobalSparseMappingFlow::Fail(
    domain::sfm::SparseMappingFailure failure) {
  result_.set_failure(failure);
  return std::move(result_);
}

domain::sfm::SparseMappingResult GlobalSparseMappingFlow::Stop() {
  result_.set_is_stopped(true);
  return std::move(result_);
}

}  // namespace phase::core::module
