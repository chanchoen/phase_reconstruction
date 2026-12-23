#ifndef CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_GLOBAL_SPARSE_MAPPING_FLOW_H_
#define CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_GLOBAL_SPARSE_MAPPING_FLOW_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>

#include "core/geometry/structure_from_motion/view_graph_rotation_calculator.h"
#include "core/module/reconstruction/pose_solve/stage_seconds_recorder.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/bundle_adjustment_solver.h"
#include "core/ports/reconstruction/global_positioning_solver.h"
#include "core/ports/reconstruction/sparse_mapper.h"
#include "domain/sfm/sfm_reconstruction.h"
#include "domain/sfm/sparse_mapping_result.h"
#include "domain/sfm/track_set.h"
#include "domain/sfm/view_graph.h"

namespace phase::core::module {

class GlobalSparseMappingFlow {
 public:
  static domain::sfm::SparseMappingResult Run(
      ports::GlobalPositioningSolver& positioning, ports::BundleAdjustmentSolver& adjustment,
      const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory,
      std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token);

 private:
  GlobalSparseMappingFlow(ports::GlobalPositioningSolver& positioning,
                          ports::BundleAdjustmentSolver& adjustment,
                          std::shared_ptr<ports::ProgressReporter> progress_reporter,
                          std::stop_token stop_token);
  GlobalSparseMappingFlow(const GlobalSparseMappingFlow&) = delete;
  GlobalSparseMappingFlow& operator=(const GlobalSparseMappingFlow&) = delete;

  domain::sfm::SparseMappingResult Map(const domain::sfm::ViewGraph& view_graph,
                                       const std::filesystem::path& model_directory);
  std::optional<geometry::ViewGraphRotations> EstimateRotations(domain::sfm::ViewGraph* graph);
  static domain::sfm::SfmReconstruction Assemble(const domain::sfm::ViewGraph& graph,
                                                 const geometry::ViewGraphRotations& rotations,
                                                 const domain::sfm::TrackSet& tracks);
  static void ScatterStartPositions(domain::sfm::SfmReconstruction* reconstruction);
  bool PositionCameras(domain::sfm::SfmReconstruction* reconstruction);
  bool AdjustBundles(domain::sfm::SfmReconstruction* reconstruction);
  static std::optional<domain::sfm::SfmReconstruction> FilterByAngle(
      const domain::sfm::SfmReconstruction& reconstruction);
  static std::optional<domain::sfm::SfmReconstruction> FilterByReprojection(
      const domain::sfm::SfmReconstruction& reconstruction, double max_normalized_error);
  static std::optional<domain::sfm::SfmReconstruction> FilterByFinalThresholds(
      const domain::sfm::SfmReconstruction& reconstruction);
  void FinishStage(const std::string& name, float end_fraction);
  domain::sfm::SparseMappingResult Fail(domain::sfm::SparseMappingFailure failure);
  domain::sfm::SparseMappingResult Stop();

  static constexpr int kAdjustmentRoundCount_ = 3;
  static constexpr double kMaxAngleDegrees_ = 1.0;
  static constexpr double kMaxNormalizedError_ = 1e-2;
  static constexpr double kMinFilteredFraction_ = 1e-3;
  static constexpr double kMinTriangulationAngleDegrees_ = 1.0;
  static constexpr std::size_t kMinImageObservationCount_ = 15;
  static constexpr double kStartHalfExtent_ = 100.0;
  static constexpr std::uint32_t kStartSeed_ = 20261203;
  static constexpr float kFocalLengthEnd_ = 0.05f;
  static constexpr float kRelativePoseEnd_ = 0.15f;
  static constexpr float kRotationEnd_ = 0.2f;
  static constexpr float kTrackEnd_ = 0.25f;
  static constexpr float kPositioningEnd_ = 0.45f;
  static constexpr float kAdjustmentEnd_ = 0.9f;

  ports::GlobalPositioningSolver& positioning_;
  ports::BundleAdjustmentSolver& adjustment_;
  std::shared_ptr<ports::ProgressReporter> progress_reporter_;
  std::stop_token stop_token_;
  domain::sfm::SparseMappingResult result_;
  StageSecondsRecorder stages_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_GLOBAL_SPARSE_MAPPING_FLOW_H_
