#include "apps/library/solve_poses_use_case.h"

#include <stdexcept>
#include <utility>

#include "core/io/path/path_text_converter.h"

namespace phase::apps::library {

core::module::PoseSolveWithSfmResult SolvePosesUseCase::Run(
    const std::vector<std::string>& image_names,
    const core::module::PoseSolveWithSfmOptions& options,
    std::shared_ptr<core::ports::ImageFeatureExtractor> feature_extractor,
    std::shared_ptr<core::ports::ImageFeatureMatcher> feature_matcher,
    std::shared_ptr<core::ports::SparseMapper> sparse_mapper,
    std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token) {
  core::module::PoseSolveWithSfmResult solved = core::module::PoseSolveWithSfm::Run(
      image_names, options, std::move(feature_extractor), std::move(feature_matcher),
      std::move(sparse_mapper), std::move(progress), stop_token);
  if (!solved.is_stopped() && solved.failure() != core::module::PoseSolveWithSfmFailure::kNone) {
    throw std::runtime_error(FailureText(solved));
  }
  return solved;
}

std::string SolvePosesUseCase::FailureText(const core::module::PoseSolveWithSfmResult& solved) {
  const std::string where =
      solved.failure_path().empty()
          ? std::string()
          : " ('" + core::io::PathTextConverter::Run(solved.failure_path()) + "')";
  switch (solved.failure()) {
    case core::module::PoseSolveWithSfmFailure::kTooFewImages:
      return "Structure from motion needs at least two images.";
    case core::module::PoseSolveWithSfmFailure::kUnreadableImage:
      return "An image could not be read" + where + ".";
    case core::module::PoseSolveWithSfmFailure::kImageSizeMismatch:
      return "The images differ in size; with a single camera they must match" + where + ".";
    case core::module::PoseSolveWithSfmFailure::kNoConnectedImages:
      return "No two images could be matched; the images may not overlap.";
    case core::module::PoseSolveWithSfmFailure::kNoRegisteredImage:
    case core::module::PoseSolveWithSfmFailure::kNoUsableImage:
      return "No image could be registered.";
    default:
      return "Structure from motion failed (code " +
             std::to_string(static_cast<int>(solved.failure())) + ")" + where + ".";
  }
}

}  // namespace phase::apps::library
