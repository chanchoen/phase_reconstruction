#ifndef CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_POSE_SOLVE_WITH_SFM_H_
#define CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_POSE_SOLVE_WITH_SFM_H_

#include <cstddef>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/metric/registration_statistics_calculator.h"
#include "core/module/reconstruction/pose_solve/feature_matching_flow.h"
#include "core/module/reconstruction/pose_solve/sfm_image_reader.h"
#include "core/module/reconstruction/pose_solve/view_import_report_calculator.h"
#include "core/module/reconstruction/view_loading/optimization_view_loader_with_sparse_model.h"
#include "core/module/reconstruction/view_loading/view_loading_result.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/image_feature_extractor.h"
#include "core/ports/reconstruction/image_feature_matcher.h"
#include "core/ports/reconstruction/sparse_mapper.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::module {

class PoseSolveWithSfmOptions {
 public:
  domain::sfm::SfmMatcherChoice matcher() const;
  void set_matcher(domain::sfm::SfmMatcherChoice matcher);
  int sequential_overlap() const;
  void set_sequential_overlap(int sequential_overlap);
  bool single_camera() const;
  void set_single_camera(bool single_camera);
  domain::sfm::SfmCameraModel camera_model() const;
  void set_camera_model(domain::sfm::SfmCameraModel camera_model);
  int max_feature_image_size() const;
  void set_max_feature_image_size(int max_feature_image_size);
  int max_long_side() const;
  void set_max_long_side(int max_long_side);
  const std::shared_ptr<cache::ViewImageCache>& view_image_cache() const;
  void set_view_image_cache(std::shared_ptr<cache::ViewImageCache> view_image_cache);
  const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
  stored_images() const;
  void set_stored_images(
      const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
          stored_images);

 private:
  domain::sfm::SfmMatcherChoice matcher_ = domain::sfm::SfmMatcherChoice::kAuto;
  int sequential_overlap_ = FeatureMatchingOptions::kDefaultSequentialOverlap_;
  bool single_camera_ = true;
  domain::sfm::SfmCameraModel camera_model_ = domain::sfm::SfmCameraModel::kSimpleRadial;
  int max_feature_image_size_ = FeatureMatchingOptions::kDefaultMaxImageSize_;
  int max_long_side_ = OptimizationViewLoadingOptions::kDefaultMaxLongSide_;
  std::shared_ptr<cache::ViewImageCache> view_image_cache_;
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> stored_images_;
};

enum class PoseSolveWithSfmFailure {
  kNone,
  kMissingSolver,
  kTooFewImages,
  kInvalidOptions,
  kUnreadableImage,
  kImageSizeMismatch,
  kNoConnectedImages,
  kUnwritableModel,
  kUnreadableModel,
  kViewLoadingFailed,
  kNoRegisteredImage,
  kNoUsableImage,
};

enum class SfmRegistrationWarning {
  kNone,
  kUnregisteredImages,
  kUnregisteredWithExhaustiveMatcher
};

class PoseSolveWithSfmResult {
 public:
  bool is_stopped() const;
  void set_is_stopped(bool is_stopped);
  PoseSolveWithSfmFailure failure() const;
  void set_failure(PoseSolveWithSfmFailure failure);
  const std::filesystem::path& failure_path() const;
  void set_failure_path(const std::filesystem::path& failure_path);
  std::size_t oriented_image_count() const;
  void set_oriented_image_count(std::size_t oriented_image_count);
  domain::sfm::SfmMatcher matcher() const;
  void set_matcher(domain::sfm::SfmMatcher matcher);
  const std::vector<std::pair<std::string, double>>& stage_seconds() const;
  std::vector<std::pair<std::string, double>>& stage_seconds();
  void set_stage_seconds(const std::vector<std::pair<std::string, double>>& stage_seconds);
  bool uses_loop_detection() const;
  void set_uses_loop_detection(bool uses_loop_detection);
  double sfm_seconds() const;
  void set_sfm_seconds(double sfm_seconds);
  const std::shared_ptr<domain::frame::SparseModel>& model() const;
  void set_model(std::shared_ptr<domain::frame::SparseModel> model);
  const ViewLoadingResult& loaded() const;
  ViewLoadingResult& loaded();
  void set_loaded(const ViewLoadingResult& loaded);
  const ViewImportReport& report() const;
  ViewImportReport& report();
  void set_report(const ViewImportReport& report);
  const geometry::RegistrationStatistics& registration() const;
  geometry::RegistrationStatistics& registration();
  void set_registration(const geometry::RegistrationStatistics& registration);
  SfmRegistrationWarning registration_warning() const;
  void set_registration_warning(SfmRegistrationWarning registration_warning);

 private:
  bool is_stopped_ = false;
  PoseSolveWithSfmFailure failure_ = PoseSolveWithSfmFailure::kNone;
  std::filesystem::path failure_path_;
  std::size_t oriented_image_count_ = 0;
  domain::sfm::SfmMatcher matcher_ = domain::sfm::SfmMatcher::kSequential;
  std::vector<std::pair<std::string, double>> stage_seconds_;
  bool uses_loop_detection_ = false;
  double sfm_seconds_ = 0.0;
  std::shared_ptr<domain::frame::SparseModel> model_;
  ViewLoadingResult loaded_;
  ViewImportReport report_;
  geometry::RegistrationStatistics registration_;
  SfmRegistrationWarning registration_warning_ = SfmRegistrationWarning::kNone;
};

class PoseSolveWithSfm {
 public:
  static PoseSolveWithSfmResult Run(const std::vector<std::string>& image_names,
                                    const PoseSolveWithSfmOptions& options,
                                    std::shared_ptr<ports::ImageFeatureExtractor> extractor,
                                    std::shared_ptr<ports::ImageFeatureMatcher> matcher,
                                    std::shared_ptr<ports::SparseMapper> mapper,
                                    std::shared_ptr<ports::ProgressReporter> progress_reporter,
                                    std::stop_token stop_token = {});

  static constexpr const char* kSolverVersion_ = "PhaseTransition SfM 1";
  static constexpr const char* kMapperName_ = "global";

 private:
  struct SolveReporters {
    std::shared_ptr<ports::ProgressReporter> features;
    std::shared_ptr<ports::ProgressReporter> mapping;
    std::shared_ptr<ports::ProgressReporter> load;
  };

  struct SolvePorts {
    ports::ImageFeatureExtractor* extractor = nullptr;
    ports::ImageFeatureMatcher* matcher = nullptr;
    ports::SparseMapper* mapper = nullptr;
  };

  static std::optional<PoseSolveWithSfmFailure> FindInputFailure(
      const std::vector<std::string>& image_names, const PoseSolveWithSfmOptions& options,
      const SolvePorts& solve_ports);
  static PoseSolveWithSfmResult Fail(PoseSolveWithSfmFailure failure,
                                     PoseSolveWithSfmResult result = {});
  static SolveReporters CalculateReporters(
      std::shared_ptr<ports::ProgressReporter> progress_reporter);
  static std::size_t CountOrientedImages(
      const std::vector<std::string>& image_names,
      const std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>&
          stored_images);
  static bool SolvePoses(const std::vector<std::string>& names,
                         const PoseSolveWithSfmOptions& options, const SolvePorts& solve_ports,
                         const SolveReporters& reporters, std::stop_token stop_token,
                         PoseSolveWithSfmResult* result);
  static FeatureMatchingOptions CalculateMatchingOptions(const PoseSolveWithSfmOptions& options);
  static domain::sfm::SfmMatcher CalculateMatcher(domain::sfm::SfmMatcherChoice matcher);
  static bool MatchAndMap(const std::vector<std::string>& names,
                          const FeatureMatchingOptions& matching_options, const SfmImages& images,
                          const SolvePorts& solve_ports, const SolveReporters& reporters,
                          std::stop_token stop_token, PoseSolveWithSfmResult* result);
  static SfmImages CalculateImages(const PoseSolveWithSfmOptions& options);
  static std::optional<domain::sfm::SfmReconstruction> ColorPoints(
      const domain::sfm::SparseMappingResult& mapped, const SfmImages& images,
      std::stop_token stop_token, PoseSolveWithSfmResult* result);
  static std::shared_ptr<domain::frame::SparseModel> ConvertModel(
      const domain::sfm::SfmReconstruction& reconstruction);
  static bool MarkMatchingFailure(const FeatureMatchingResult& matched,
                                  PoseSolveWithSfmResult* result);
  static bool MarkMappingFailure(const domain::sfm::SparseMappingResult& mapped,
                                 PoseSolveWithSfmResult* result);
  static double CalculateTotalSeconds(
      const std::vector<std::pair<std::string, double>>& stage_seconds);
  static bool LoadSolvedViews(const PoseSolveWithSfmOptions& options,
                              std::shared_ptr<ports::ProgressReporter> reporter,
                              std::stop_token stop_token, PoseSolveWithSfmResult* result);
  static void MarkFailure(PoseSolveWithSfmFailure failure, const std::filesystem::path& path,
                          PoseSolveWithSfmResult* result);
  static void MarkRegistration(std::size_t image_count, PoseSolveWithSfmResult* result);

  static constexpr float kFeatureEnd_ = 0.6f;
  static constexpr float kSolveEnd_ = 0.9f;
  static constexpr const char* kMappingStageName_ = "mapping";
  static constexpr const char* kPointColorStageName_ = "point colors";
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_POSE_SOLVE_WITH_SFM_H_
