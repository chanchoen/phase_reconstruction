#ifndef APPS_CLI_CLI_OPTIONS_H_
#define APPS_CLI_CLI_OPTIONS_H_

#include <filesystem>
#include <string>

#include "core/geometry/optimization/optimization_quality_settings_calculator.h"
#include "core/module/reconstruction/depth_estimation/depth_surface_point_flow.h"
#include "core/module/reconstruction/depth_estimation/sparse_point_cloud_merge_calculator.h"
#include "core/module/reconstruction/pose_solve/feature_matching_flow.h"
#include "core/module/reconstruction/pose_solve/pose_solve_with_sfm.h"
#include "domain/frame/stored_image_size_policy.h"
#include "domain/sfm/sfm_camera_model.h"
#include "domain/sfm/sfm_matcher.h"
#include "domain/splat/optimization_settings.h"

namespace phase::apps::cli {

enum class CliCommand { kExtract, kSfm, kDepth, kTrain, kRun, kHelp };

// What one invocation of phase_reconstruction asks for; defaults are the private engine's step
// defaults (video 10 fps at 800 px with keyframe selection, automatic matcher, simple radial
// camera, 2 cm depth point spacing, Standard quality, every 8th view held out).
class CliOptions {
 public:
  CliCommand command() const;
  void set_command(CliCommand command);
  const std::filesystem::path& video() const;
  void set_video(const std::filesystem::path& video);
  const std::filesystem::path& images() const;
  void set_images(const std::filesystem::path& images);
  const std::filesystem::path& dataset() const;
  void set_dataset(const std::filesystem::path& dataset);
  const std::filesystem::path& output() const;
  void set_output(const std::filesystem::path& output);
  const std::filesystem::path& model_directory() const;
  void set_model_directory(const std::filesystem::path& model_directory);
  const std::filesystem::path& init_points() const;
  void set_init_points(const std::filesystem::path& init_points);
  double frames_per_second() const;
  void set_frames_per_second(double frames_per_second);
  int video_max_long_side() const;
  void set_video_max_long_side(int video_max_long_side);
  bool selects_keyframes() const;
  void set_selects_keyframes(bool selects_keyframes);
  domain::sfm::SfmMatcherChoice matcher() const;
  void set_matcher(domain::sfm::SfmMatcherChoice matcher);
  domain::sfm::SfmCameraModel camera_model() const;
  void set_camera_model(domain::sfm::SfmCameraModel camera_model);
  float point_spacing() const;
  void set_point_spacing(float point_spacing);
  int point_budget() const;
  void set_point_budget(int point_budget);
  bool estimates_depth() const;
  void set_estimates_depth(bool estimates_depth);
  domain::splat::OptimizationQuality quality() const;
  void set_quality(domain::splat::OptimizationQuality quality);
  int iterations_per_image() const;
  void set_iterations_per_image(int iterations_per_image);
  int holdout_every_nth() const;
  void set_holdout_every_nth(int holdout_every_nth);

  static constexpr double kDefaultFramesPerSecond_ = 10.0;
  static constexpr int kDefaultVideoMaxLongSide_ =
      domain::frame::StoredImageSizePolicy::kMaxLongSide_;
  static constexpr float kDefaultPointSpacing_ =
      core::module::DepthSurfacePointOptions::kDefaultPointSpacing_;
  static constexpr int kDefaultPointBudget_ =
      core::module::SparsePointCloudMergeCalculator::kDefaultPointBudget_;
  static constexpr int kDefaultIterationsPerImage_ = static_cast<int>(
      core::geometry::OptimizationQualitySettingsCalculator::kDefaultIterationsPerView_);
  static constexpr int kDefaultHoldoutEveryNth_ = 8;

 private:
  CliCommand command_ = CliCommand::kHelp;
  std::filesystem::path video_;
  std::filesystem::path images_;
  std::filesystem::path dataset_;
  std::filesystem::path output_;
  std::filesystem::path model_directory_;
  std::filesystem::path init_points_;
  double frames_per_second_ = kDefaultFramesPerSecond_;
  int video_max_long_side_ = kDefaultVideoMaxLongSide_;
  bool selects_keyframes_ = true;
  domain::sfm::SfmMatcherChoice matcher_ = domain::sfm::SfmMatcherChoice::kAuto;
  domain::sfm::SfmCameraModel camera_model_ = domain::sfm::SfmCameraModel::kSimpleRadial;
  float point_spacing_ = kDefaultPointSpacing_;
  int point_budget_ = kDefaultPointBudget_;
  bool estimates_depth_ = true;
  domain::splat::OptimizationQuality quality_ = domain::splat::OptimizationQuality::kStandard;
  int iterations_per_image_ = kDefaultIterationsPerImage_;
  int holdout_every_nth_ = kDefaultHoldoutEveryNth_;
};

}  // namespace phase::apps::cli

#endif  // APPS_CLI_CLI_OPTIONS_H_
