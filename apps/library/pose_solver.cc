#include "apps/library/pose_solver.h"

#include <algorithm>
#include <filesystem>
#include <iterator>
#include <stdexcept>
#include <utility>

#include "core/geometry/transform/rotation_converter.h"
#include "core/io/path/path_text_converter.h"
#include "core/ports/reconstruction/sparse_mapper.h"
#include "domain/sfm/sparse_mapping_result.h"
#include "infrastructure/sfm/sparse_mapper_with_global_positioning.h"
#include "infrastructure/sfm/vulkan/bundle_adjustment_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/global_positioning_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/image_feature_extractor_with_vulkan.h"
#include "infrastructure/sfm/vulkan/image_feature_matcher_with_vulkan.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"

namespace phase::apps::library {
namespace {

// Keeps what the mapper solved: the pose solve result has no 2D observations.
class TrackKeepingSparseMapper final : public core::ports::SparseMapper {
 public:
  TrackKeepingSparseMapper(std::shared_ptr<core::ports::SparseMapper> mapper,
                           domain::sfm::SfmReconstruction* tracks)
      : mapper_(std::move(mapper)), tracks_(tracks) {}

  domain::sfm::SparseMappingResult Run(
      const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory,
      std::shared_ptr<core::ports::ProgressReporter> progress_reporter,
      std::stop_token stop_token) override {
    domain::sfm::SparseMappingResult mapped =
        mapper_->Run(view_graph, model_directory, std::move(progress_reporter), stop_token);
    *tracks_ = mapped.reconstruction();
    return mapped;
  }

 private:
  std::shared_ptr<core::ports::SparseMapper> mapper_;
  domain::sfm::SfmReconstruction* tracks_;
};

}  // namespace

core::module::PoseSolveWithSfmResult PoseSolver::Run(
    const std::vector<std::string>& image_names,
    const core::module::PoseSolveWithSfmOptions& options,
    std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token,
    domain::sfm::SfmReconstruction* tracks) {
  const std::shared_ptr<infrastructure::sfm::StructureFromMotionDevice> device =
      std::make_shared<infrastructure::sfm::StructureFromMotionDevice>();
  std::shared_ptr<core::ports::SparseMapper> mapper =
      std::make_shared<infrastructure::sfm::SparseMapperWithGlobalPositioning>(
          std::make_shared<infrastructure::sfm::GlobalPositioningSolverWithVulkan>(device),
          std::make_shared<infrastructure::sfm::BundleAdjustmentSolverWithVulkan>(device));
  if (tracks != nullptr) {
    mapper = std::make_shared<TrackKeepingSparseMapper>(std::move(mapper), tracks);
  }
  core::module::PoseSolveWithSfmResult solved = core::module::PoseSolveWithSfm::Run(
      image_names, options,
      std::make_shared<infrastructure::sfm::ImageFeatureExtractorWithVulkan>(device),
      std::make_shared<infrastructure::sfm::ImageFeatureMatcherWithVulkan>(device),
      std::move(mapper), progress, stop_token);
  if (!solved.is_stopped() && solved.failure() != core::module::PoseSolveWithSfmFailure::kNone) {
    throw std::runtime_error(FailureText(solved));
  }
  if (tracks != nullptr && !solved.is_stopped()) {
    MatchSolvedModel(*solved.model(), tracks);
  }
  return solved;
}

// The solved model is the mapper's result with point colors, turned so that z is up. Its point ids
// are the track numbers from 1 on, and every image has turned by the same rotation.
void PoseSolver::MatchSolvedModel(const domain::frame::SparseModel& model,
                                  domain::sfm::SfmReconstruction* tracks) {
  const domain::frame::SparseImage& image = model.images().front();
  const auto id =
      std::find(tracks->image_ids().begin(), tracks->image_ids().end(), image.image_id());
  const auto index = static_cast<std::size_t>(std::distance(tracks->image_ids().begin(), id));
  const Eigen::Matrix3d solved_from_model =
      tracks->rotations_camera_from_world().at(index).transpose() *
      core::geometry::RotationConverter::ToMatrix(image.quaternion_camera_from_world());
  for (Eigen::Matrix3d& rotation : tracks->rotations_camera_from_world()) {
    rotation = rotation * solved_from_model;
  }
  tracks->point_positions() = tracks->point_positions() * solved_from_model;
  tracks->point_colors().setZero(tracks->point_positions().rows(), 3);
  for (std::size_t row = 0; row < model.point_ids().size(); ++row) {
    tracks->point_colors().row(static_cast<Eigen::Index>(model.point_ids()[row] - 1)) =
        model.point_colors().row(static_cast<Eigen::Index>(row));
  }
}

std::string PoseSolver::FailureText(const core::module::PoseSolveWithSfmResult& solved) {
  using Failure = core::module::PoseSolveWithSfmFailure;
  const std::string where =
      solved.failure_path().empty()
          ? std::string()
          : " ('" + core::io::PathTextConverter::Run(solved.failure_path()) + "')";
  switch (solved.failure()) {
    case Failure::kTooFewImages:
      return "Structure from motion needs at least two images.";
    case Failure::kUnreadableImage:
      return "An image could not be read" + where + ".";
    case Failure::kImageSizeMismatch:
      return "The images differ in size; with a single camera they must match" + where + ".";
    case Failure::kNoConnectedImages:
      return "No two images could be matched; the images may not overlap.";
    case Failure::kNoRegisteredImage:
    case Failure::kNoUsableImage:
      return "No image could be registered.";
    default:
      return "Structure from motion failed (code " +
             std::to_string(static_cast<int>(solved.failure())) + ")" + where + ".";
  }
}

}  // namespace phase::apps::library
