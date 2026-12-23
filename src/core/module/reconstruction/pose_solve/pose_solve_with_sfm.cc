#include "core/module/reconstruction/pose_solve/pose_solve_with_sfm.h"

#include <utility>

#include "core/geometry/registration/sparse_world_up_aligner.h"
#include "core/io/pose_model/parsed_pose_model_sparse_model_converter.h"
#include "core/io/pose_model/sfm_reconstruction_pose_model_converter.h"
#include "core/module/reconstruction/pose_solve/stage_seconds_recorder.h"
#include "core/module/reconstruction/pose_solve/track_color_calculator.h"

namespace phase::core::module {

domain::sfm::SfmMatcherChoice PoseSolveWithSfmOptions::matcher() const {
  return matcher_;
}

void PoseSolveWithSfmOptions::set_matcher(domain::sfm::SfmMatcherChoice matcher) {
  matcher_ = matcher;
}

int PoseSolveWithSfmOptions::sequential_overlap() const {
  return sequential_overlap_;
}

void PoseSolveWithSfmOptions::set_sequential_overlap(int sequential_overlap) {
  sequential_overlap_ = sequential_overlap;
}

bool PoseSolveWithSfmOptions::single_camera() const {
  return single_camera_;
}

void PoseSolveWithSfmOptions::set_single_camera(bool single_camera) {
  single_camera_ = single_camera;
}

domain::sfm::SfmCameraModel PoseSolveWithSfmOptions::camera_model() const {
  return camera_model_;
}

void PoseSolveWithSfmOptions::set_camera_model(domain::sfm::SfmCameraModel camera_model) {
  camera_model_ = camera_model;
}

int PoseSolveWithSfmOptions::max_feature_image_size() const {
  return max_feature_image_size_;
}

void PoseSolveWithSfmOptions::set_max_feature_image_size(int max_feature_image_size) {
  max_feature_image_size_ = max_feature_image_size;
}

int PoseSolveWithSfmOptions::max_long_side() const {
  return max_long_side_;
}

void PoseSolveWithSfmOptions::set_max_long_side(int max_long_side) {
  max_long_side_ = max_long_side;
}

const std::shared_ptr<cache::ViewImageCache>& PoseSolveWithSfmOptions::view_image_cache() const {
  return view_image_cache_;
}

void PoseSolveWithSfmOptions::set_view_image_cache(
    std::shared_ptr<cache::ViewImageCache> view_image_cache) {
  view_image_cache_ = std::move(view_image_cache);
}

const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
PoseSolveWithSfmOptions::stored_images() const {
  return stored_images_;
}

void PoseSolveWithSfmOptions::set_stored_images(
    const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
        stored_images) {
  stored_images_ = stored_images;
}

bool PoseSolveWithSfmResult::is_stopped() const {
  return is_stopped_;
}

void PoseSolveWithSfmResult::set_is_stopped(bool is_stopped) {
  is_stopped_ = is_stopped;
}

PoseSolveWithSfmFailure PoseSolveWithSfmResult::failure() const {
  return failure_;
}

void PoseSolveWithSfmResult::set_failure(PoseSolveWithSfmFailure failure) {
  failure_ = failure;
}

const std::filesystem::path& PoseSolveWithSfmResult::failure_path() const {
  return failure_path_;
}

void PoseSolveWithSfmResult::set_failure_path(const std::filesystem::path& failure_path) {
  failure_path_ = failure_path;
}

std::size_t PoseSolveWithSfmResult::oriented_image_count() const {
  return oriented_image_count_;
}

void PoseSolveWithSfmResult::set_oriented_image_count(std::size_t oriented_image_count) {
  oriented_image_count_ = oriented_image_count;
}

domain::sfm::SfmMatcher PoseSolveWithSfmResult::matcher() const {
  return matcher_;
}

void PoseSolveWithSfmResult::set_matcher(domain::sfm::SfmMatcher matcher) {
  matcher_ = matcher;
}

const std::vector<std::pair<std::string, double>>& PoseSolveWithSfmResult::stage_seconds() const {
  return stage_seconds_;
}

std::vector<std::pair<std::string, double>>& PoseSolveWithSfmResult::stage_seconds() {
  return stage_seconds_;
}

void PoseSolveWithSfmResult::set_stage_seconds(
    const std::vector<std::pair<std::string, double>>& stage_seconds) {
  stage_seconds_ = stage_seconds;
}

bool PoseSolveWithSfmResult::uses_loop_detection() const {
  return uses_loop_detection_;
}

void PoseSolveWithSfmResult::set_uses_loop_detection(bool uses_loop_detection) {
  uses_loop_detection_ = uses_loop_detection;
}

double PoseSolveWithSfmResult::sfm_seconds() const {
  return sfm_seconds_;
}

void PoseSolveWithSfmResult::set_sfm_seconds(double sfm_seconds) {
  sfm_seconds_ = sfm_seconds;
}

const std::shared_ptr<domain::frame::SparseModel>& PoseSolveWithSfmResult::model() const {
  return model_;
}

void PoseSolveWithSfmResult::set_model(std::shared_ptr<domain::frame::SparseModel> model) {
  model_ = std::move(model);
}

const ViewLoadingResult& PoseSolveWithSfmResult::loaded() const {
  return loaded_;
}

ViewLoadingResult& PoseSolveWithSfmResult::loaded() {
  return loaded_;
}

void PoseSolveWithSfmResult::set_loaded(const ViewLoadingResult& loaded) {
  loaded_ = loaded;
}

const ViewImportReport& PoseSolveWithSfmResult::report() const {
  return report_;
}

ViewImportReport& PoseSolveWithSfmResult::report() {
  return report_;
}

void PoseSolveWithSfmResult::set_report(const ViewImportReport& report) {
  report_ = report;
}

const geometry::RegistrationStatistics& PoseSolveWithSfmResult::registration() const {
  return registration_;
}

geometry::RegistrationStatistics& PoseSolveWithSfmResult::registration() {
  return registration_;
}

void PoseSolveWithSfmResult::set_registration(
    const geometry::RegistrationStatistics& registration) {
  registration_ = registration;
}

SfmRegistrationWarning PoseSolveWithSfmResult::registration_warning() const {
  return registration_warning_;
}

void PoseSolveWithSfmResult::set_registration_warning(SfmRegistrationWarning registration_warning) {
  registration_warning_ = registration_warning;
}

PoseSolveWithSfmResult PoseSolveWithSfm::Run(
    const std::vector<std::string>& image_names, const PoseSolveWithSfmOptions& options,
    std::shared_ptr<ports::ImageFeatureExtractor> extractor,
    std::shared_ptr<ports::ImageFeatureMatcher> matcher,
    std::shared_ptr<ports::SparseMapper> mapper,
    std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token) {
  SolvePorts solve_ports;
  solve_ports.extractor = extractor.get();
  solve_ports.matcher = matcher.get();
  solve_ports.mapper = mapper.get();
  if (const std::optional<PoseSolveWithSfmFailure> failure =
          FindInputFailure(image_names, options, solve_ports)) {
    return Fail(*failure);
  }
  PoseSolveWithSfmResult result;
  result.set_oriented_image_count(CountOrientedImages(image_names, options.stored_images()));
  const SolveReporters reporters = CalculateReporters(std::move(progress_reporter));
  if (!SolvePoses(image_names, options, solve_ports, reporters, stop_token, &result) ||
      !LoadSolvedViews(options, reporters.load, stop_token, &result)) {
    return result;
  }
  MarkRegistration(image_names.size(), &result);
  geometry::SparseWorldUpAligner::Run(&result.loaded().views(), result.model().get());
  return result;
}

std::optional<PoseSolveWithSfmFailure> PoseSolveWithSfm::FindInputFailure(
    const std::vector<std::string>& image_names, const PoseSolveWithSfmOptions& options,
    const SolvePorts& solve_ports) {
  if (solve_ports.extractor == nullptr || solve_ports.matcher == nullptr ||
      solve_ports.mapper == nullptr) {
    return PoseSolveWithSfmFailure::kMissingSolver;
  }
  if (image_names.size() < ports::SparseMapper::kMinImageCount_) {
    return PoseSolveWithSfmFailure::kTooFewImages;
  }
  if (options.sequential_overlap() < FeatureMatchingFlow::kMinSequentialOverlap_ ||
      options.max_feature_image_size() < 0) {
    return PoseSolveWithSfmFailure::kInvalidOptions;
  }
  return std::nullopt;
}

PoseSolveWithSfmResult PoseSolveWithSfm::Fail(PoseSolveWithSfmFailure failure,
                                              PoseSolveWithSfmResult result) {
  result.set_failure(failure);
  return result;
}

PoseSolveWithSfm::SolveReporters PoseSolveWithSfm::CalculateReporters(
    std::shared_ptr<ports::ProgressReporter> progress_reporter) {
  SolveReporters reporters;
  reporters.features = progress_reporter->GenerateSubReporter(0.0f, kFeatureEnd_ * kSolveEnd_);
  reporters.mapping = progress_reporter->GenerateSubReporter(kFeatureEnd_ * kSolveEnd_, kSolveEnd_);
  reporters.load = progress_reporter->GenerateSubReporter(kSolveEnd_, 1.0f);
  return reporters;
}

std::size_t PoseSolveWithSfm::CountOrientedImages(
    const std::vector<std::string>& image_names,
    const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
        stored_images) {
  std::size_t count = 0;
  for (const std::string& name : image_names) {
    const auto it = stored_images.find(name);
    if (it != stored_images.end() && it->second != nullptr && it->second->orientation() != 1) {
      ++count;
    }
  }
  return count;
}

bool PoseSolveWithSfm::SolvePoses(const std::vector<std::string>& names,
                                  const PoseSolveWithSfmOptions& options,
                                  const SolvePorts& solve_ports, const SolveReporters& reporters,
                                  std::stop_token stop_token, PoseSolveWithSfmResult* result) {
  const FeatureMatchingOptions matching_options = CalculateMatchingOptions(options);
  result->set_matcher(matching_options.matcher());
  const SfmImages images = CalculateImages(options);
  if (!MatchAndMap(names, matching_options, images, solve_ports, reporters, stop_token, result)) {
    return false;
  }
  if (stop_token.stop_requested()) {
    result->set_is_stopped(true);
    return false;
  }
  result->set_sfm_seconds(CalculateTotalSeconds(result->stage_seconds()));
  return true;
}

FeatureMatchingOptions PoseSolveWithSfm::CalculateMatchingOptions(
    const PoseSolveWithSfmOptions& options) {
  FeatureMatchingOptions matching;
  matching.set_matcher(CalculateMatcher(options.matcher()));
  matching.set_sequential_overlap(options.sequential_overlap());
  matching.set_single_camera(options.single_camera());
  matching.set_camera_model(options.camera_model());
  matching.set_max_image_size(options.max_feature_image_size());
  return matching;
}

domain::sfm::SfmMatcher PoseSolveWithSfm::CalculateMatcher(domain::sfm::SfmMatcherChoice matcher) {
  switch (matcher) {
    case domain::sfm::SfmMatcherChoice::kAuto:
      return domain::sfm::SfmMatcher::kSequential;
    case domain::sfm::SfmMatcherChoice::kExhaustive:
      return domain::sfm::SfmMatcher::kExhaustive;
    case domain::sfm::SfmMatcherChoice::kVocabTree:
      return domain::sfm::SfmMatcher::kVocabTree;
    case domain::sfm::SfmMatcherChoice::kSequential:
      return domain::sfm::SfmMatcher::kSequential;
  }
  return domain::sfm::SfmMatcher::kSequential;
}

bool PoseSolveWithSfm::MatchAndMap(const std::vector<std::string>& names,
                                   const FeatureMatchingOptions& matching_options,
                                   const SfmImages& images, const SolvePorts& solve_ports,
                                   const SolveReporters& reporters, std::stop_token stop_token,
                                   PoseSolveWithSfmResult* result) {
  const FeatureMatchingResult matched =
      FeatureMatchingFlow::Run(images, names, matching_options, *solve_ports.extractor,
                               *solve_ports.matcher, reporters.features, stop_token);
  result->stage_seconds() = matched.stage_seconds();
  result->set_uses_loop_detection(matched.uses_loop_detection());
  if (!MarkMatchingFailure(matched, result)) {
    return false;
  }
  const domain::sfm::SparseMappingResult mapped = solve_ports.mapper->Run(
      matched.graph(), std::filesystem::path(), reporters.mapping, stop_token);
  result->stage_seconds().emplace_back(kMappingStageName_,
                                       CalculateTotalSeconds(mapped.stage_seconds()));
  if (!MarkMappingFailure(mapped, result)) {
    return false;
  }
  const std::optional<domain::sfm::SfmReconstruction> colored =
      ColorPoints(mapped, images, stop_token, result);
  if (!colored.has_value()) {
    return false;
  }
  result->set_model(ConvertModel(*colored));
  if (result->model() == nullptr) {
    MarkFailure(PoseSolveWithSfmFailure::kUnreadableModel, std::filesystem::path(), result);
    return false;
  }
  return true;
}

SfmImages PoseSolveWithSfm::CalculateImages(const PoseSolveWithSfmOptions& options) {
  SfmImages images;
  images.set_stored_images(options.stored_images());
  images.set_view_image_cache(options.view_image_cache());
  return images;
}

std::optional<domain::sfm::SfmReconstruction> PoseSolveWithSfm::ColorPoints(
    const domain::sfm::SparseMappingResult& mapped, const SfmImages& images,
    std::stop_token stop_token, PoseSolveWithSfmResult* result) {
  StageSecondsRecorder stages(result->stage_seconds());
  domain::sfm::SfmReconstruction reconstruction = mapped.reconstruction();
  reconstruction.point_colors() = TrackColorCalculator::Run(reconstruction, images, stop_token);
  stages.Finish(kPointColorStageName_);
  if (stop_token.stop_requested()) {
    result->set_is_stopped(true);
    return std::nullopt;
  }
  return reconstruction;
}

std::shared_ptr<domain::frame::SparseModel> PoseSolveWithSfm::ConvertModel(
    const domain::sfm::SfmReconstruction& reconstruction) {
  std::optional<io::ParsedPoseModel> parsed =
      io::SfmReconstructionPoseModelConverter::Run(reconstruction);
  return parsed.has_value() ? io::ParsedPoseModelSparseModelConverter::Run(&*parsed) : nullptr;
}

bool PoseSolveWithSfm::MarkMatchingFailure(const FeatureMatchingResult& matched,
                                           PoseSolveWithSfmResult* result) {
  if (matched.is_stopped()) {
    result->set_is_stopped(true);
    return false;
  }
  switch (matched.failure()) {
    case FeatureMatchingFailure::kNone:
      return true;
    case FeatureMatchingFailure::kUnreadableImage:
      MarkFailure(PoseSolveWithSfmFailure::kUnreadableImage, matched.failure_path(), result);
      return false;
    case FeatureMatchingFailure::kImageSizeMismatch:
      MarkFailure(PoseSolveWithSfmFailure::kImageSizeMismatch, matched.failure_path(), result);
      return false;
  }
  return false;
}

bool PoseSolveWithSfm::MarkMappingFailure(const domain::sfm::SparseMappingResult& mapped,
                                          PoseSolveWithSfmResult* result) {
  if (mapped.is_stopped()) {
    result->set_is_stopped(true);
    return false;
  }
  switch (mapped.failure()) {
    case domain::sfm::SparseMappingFailure::kNone:
      return true;
    case domain::sfm::SparseMappingFailure::kNoConnectedImages:
      MarkFailure(PoseSolveWithSfmFailure::kNoConnectedImages, std::filesystem::path(), result);
      return false;
    case domain::sfm::SparseMappingFailure::kUnwritableModel:
      MarkFailure(PoseSolveWithSfmFailure::kUnwritableModel, std::filesystem::path(), result);
      return false;
  }
  return false;
}

double PoseSolveWithSfm::CalculateTotalSeconds(
    const std::vector<std::pair<std::string, double>>& stage_seconds) {
  double seconds = 0.0;
  for (const auto& stage : stage_seconds) {
    seconds += stage.second;
  }
  return seconds;
}

bool PoseSolveWithSfm::LoadSolvedViews(const PoseSolveWithSfmOptions& options,
                                       std::shared_ptr<ports::ProgressReporter> reporter,
                                       std::stop_token stop_token, PoseSolveWithSfmResult* result) {
  OptimizationViewLoadingOptions view_options;
  view_options.set_max_long_side(options.max_long_side());
  view_options.set_view_image_cache(options.view_image_cache());
  view_options.set_reads_upright(true);
  view_options.set_stored_images(options.stored_images());
  result->loaded() = OptimizationViewLoaderWithSparseModel::Run(*result->model(), view_options,
                                                                reporter, stop_token);
  if (result->loaded().image_loading().failure() != OptimizationViewLoadingFailure::kNone) {
    MarkFailure(PoseSolveWithSfmFailure::kViewLoadingFailed, std::filesystem::path(), result);
    return false;
  }
  if (stop_token.stop_requested()) {
    result->set_is_stopped(true);
    return false;
  }
  result->report() = ViewImportReportCalculator::Run(*result->model(), &result->loaded());
  if (result->loaded().views().empty()) {
    result->set_failure(result->report().message().empty()
                            ? PoseSolveWithSfmFailure::kNoRegisteredImage
                            : PoseSolveWithSfmFailure::kNoUsableImage);
    return false;
  }
  reporter->Report(1.0f);
  return true;
}

void PoseSolveWithSfm::MarkFailure(PoseSolveWithSfmFailure failure,
                                   const std::filesystem::path& path,
                                   PoseSolveWithSfmResult* result) {
  result->set_failure_path(path);
  result->set_failure(failure);
}

void PoseSolveWithSfm::MarkRegistration(std::size_t image_count, PoseSolveWithSfmResult* result) {
  result->registration() =
      geometry::RegistrationStatisticsCalculator::Run(image_count, *result->model());
  if (result->registration().unregistered_count() > 0) {
    result->set_registration_warning(
        result->matcher() == domain::sfm::SfmMatcher::kExhaustive
            ? SfmRegistrationWarning::kUnregisteredWithExhaustiveMatcher
            : SfmRegistrationWarning::kUnregisteredImages);
  }
}

}  // namespace phase::core::module
