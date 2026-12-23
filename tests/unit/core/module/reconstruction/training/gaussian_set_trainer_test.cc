#include "core/module/reconstruction/training/gaussian_set_trainer.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/cache/view_image_cache.h"
#include "core/geometry/metric/image_metric_calculator.h"
#include "core/geometry/optimization/learning_rate_calculator_with_exponential_decay.h"
#include "core/geometry/optimization/scene_scale_calculator_with_camera_extent.h"
#include "core/geometry/optimization/structure_densification_schedule_calculator.h"
#include "core/module/reconstruction/training/iteration_gradient_evaluator.h"
#include "core/module/reconstruction/training/scene_optimization_test_support.h"
#include "core/ports/common/null_progress_reporter.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "core/ports/reconstruction/optimization_progress_reporter.h"
#include "core/ports/reconstruction/splat_rasterizer_resource_exhausted_error.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "test_support/code_view_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/host_training_rasterizer.h"
#include "test_support/rasterization_test_support.h"
#include "test_support/recording_progress_reporter.h"
#include "test_support/vulkan_rasterizer_test_support.h"

namespace phase::core::module {
using phase::test_support::HostTrainingRasterizer;
using ::phase::test_support::RecordingProgressReporter;

struct RingScene {
  static constexpr int kImageWidth_ = 64;
  static constexpr int kImageHeight_ = 48;
  static constexpr int kCameraCount_ = 8;
  static constexpr float kRadius_ = 3.0f;
};

static domain::frame::PinholeCamera MakeRingCamera(int index) {
  domain::frame::PinholeCamera camera =
      geometry::test_support::MakeCamera(RingScene::kImageWidth_, RingScene::kImageHeight_, 60.0f);
  const float angle = 6.283185307f * static_cast<float>(index) / RingScene::kCameraCount_;
  const Eigen::Vector3f center(RingScene::kRadius_ * std::cos(angle),
                               RingScene::kRadius_ * std::sin(angle), 1.2f);
  const Eigen::Vector3f forward = (-center).normalized();
  const Eigen::Vector3f right = forward.cross(Eigen::Vector3f::UnitZ()).normalized();
  const Eigen::Vector3f down = forward.cross(right);
  camera.rotation_camera_from_world().row(0) = right.transpose();
  camera.rotation_camera_from_world().row(1) = down.transpose();
  camera.rotation_camera_from_world().row(2) = forward.transpose();
  camera.translation_camera_from_world() = -camera.rotation_camera_from_world() * center;
  return camera;
}

static domain::splat::RenderSettings MakeRenderSettings(
    const domain::frame::PinholeCamera& camera) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(camera.width());
  settings.set_image_height(camera.height());
  return settings;
}

static domain::splat::GaussianSet GenerateGroundTruth(int count, std::uint32_t seed) {
  geometry::test_support::UniformSampler sampler(seed);
  domain::splat::GaussianSet gaussians = geometry::test_support::MakeEmptySet(1);
  for (int index = 0; index < count; ++index) {
    Eigen::Vector3f position;
    for (int axis = 0; axis < 3; ++axis) {
      const float half_extent = axis < 2 ? 0.7f : 0.4f;
      position(axis) = sampler.Sample(-half_extent, half_extent);
    }
    Eigen::Vector3f color;
    for (int channel = 0; channel < 3; ++channel) {
      color(channel) = sampler.Sample(0.05f, 0.95f);
    }
    geometry::test_support::AppendGaussian(&gaussians, position, 1.0f, sampler.Sample(0.6f, 0.95f),
                                           color);
    for (int axis = 0; axis < 3; ++axis) {
      gaussians.log_scales()(index, axis) = std::log(sampler.Sample(0.06f, 0.18f));
    }
    Eigen::Vector4f quaternion;
    for (int component = 0; component < 4; ++component) {
      quaternion(component) = sampler.Sample(-1.0f, 1.0f);
    }
    gaussians.rotations().row(index) = quaternion.normalized().transpose();
    for (Eigen::Index column = 3; column < gaussians.sh_coefficients().cols(); ++column) {
      gaussians.sh_coefficients()(index, column) = sampler.Sample(-0.1f, 0.1f);
    }
  }
  return gaussians;
}

static domain::splat::GaussianSet MakeDegradedInitialization(
    const domain::splat::GaussianSet& truth, int keep_every, std::uint32_t seed) {
  geometry::test_support::UniformSampler sampler(seed);
  domain::splat::GaussianSet gaussians = geometry::test_support::MakeEmptySet(truth.sh_degree());
  for (Eigen::Index row = 0; row < truth.size(); row += keep_every) {
    Eigen::Vector3f jitter;
    for (int axis = 0; axis < 3; ++axis) {
      jitter(axis) = sampler.Sample(-0.08f, 0.08f);
    }
    geometry::test_support::AppendGaussian(&gaussians,
                                           truth.positions().row(row).transpose() + jitter, 0.12f,
                                           0.5f, Eigen::Vector3f::Constant(0.5f));
  }
  return gaussians;
}

struct SyntheticScene {
  domain::splat::GaussianSet truth;
  std::vector<domain::frame::OptimizationView> optimization_views;
  std::vector<domain::frame::OptimizationView> held_out_views;
};

static SyntheticScene MakeSyntheticScene(int gaussian_count, std::uint32_t seed) {
  SyntheticScene scene;
  scene.truth = GenerateGroundTruth(gaussian_count, seed);
  for (int index = 0; index < RingScene::kCameraCount_; ++index) {
    domain::frame::OptimizationView view;
    view.set_camera(MakeRingCamera(index));
    view.set_image(
        phase::test_support::MakeCodeImage(*geometry::SplatForwardRasterizerWithSorting::Run(
            scene.truth, view.camera(), MakeRenderSettings(view.camera()))));
    if (index % 4 == 2) {
      scene.held_out_views.push_back(view);
    } else {
      scene.optimization_views.push_back(view);
    }
  }
  return scene;
}

static double MeanPsnr(const domain::splat::GaussianSet& gaussians,
                       const std::vector<domain::frame::OptimizationView>& views) {
  double sum = 0.0;
  cache::ViewImageCache view_image_cache;
  for (const auto& view : views) {
    const domain::frame::RenderedImage rendered = *geometry::SplatForwardRasterizerWithSorting::Run(
        gaussians, view.camera(), MakeRenderSettings(view.camera()));
    sum += geometry::ImageMetricCalculator::Run(rendered, *view_image_cache.Target(view))
               ->peak_signal_to_noise_ratio();
  }
  return sum / static_cast<double>(views.size());
}

static domain::splat::OptimizationSettings MakeSmallSceneSettings(int max_iterations,
                                                                  int max_gaussian_count) {
  domain::splat::OptimizationSettings settings = domain::splat::OptimizationSettings();
  settings.set_max_iterations(max_iterations);
  settings.set_max_gaussian_count(max_gaussian_count);
  settings.set_random_seed(2024);
  return settings;
}

TEST(GaussianSetTrainer, ReconstructsSyntheticSceneOnHeldOutViews) {
  const std::shared_ptr<core::ports::SplatRasterizerBackend> vulkan =
      phase::test_support::MakeVulkanRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << phase::test_support::VulkanRasterizerUnavailableReason();
  }
  const int gaussian_count = 32;
  const int iteration_count = 800;
  const SyntheticScene scene = MakeSyntheticScene(gaussian_count, 2);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 1, 99);
  ASSERT_EQ(initial.size(), gaussian_count);

  const domain::splat::OptimizationSettings settings =
      MakeSmallSceneSettings(iteration_count, gaussian_count);
  const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
  const SceneOptimizationResult result =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, settings, vulkan,
                               std::make_shared<cache::ViewImageCache>());
  const double seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

  const double initial_psnr = MeanPsnr(initial, scene.held_out_views);
  const double final_psnr = MeanPsnr(result.gaussians(), scene.held_out_views);
  RecordProperty("initial_held_out_psnr_db", std::to_string(initial_psnr));
  RecordProperty("final_held_out_psnr_db", std::to_string(final_psnr));
  RecordProperty("optimization_seconds", std::to_string(seconds));
  std::printf("held-out PSNR %.2f dB -> %.2f dB over %d iterations in %.2f s\n", initial_psnr,
              final_psnr, iteration_count, seconds);

  ASSERT_TRUE(result.gaussians().IsValid());
  EXPECT_GT(result.gaussians().size(), 0);
  EXPECT_LE(result.gaussians().size(), gaussian_count);
  ASSERT_EQ(result.iteration_reports().size(), static_cast<std::size_t>(iteration_count));
  EXPECT_GE(final_psnr - initial_psnr, 10.0);
  EXPECT_GT(final_psnr, 25.0);
}

TEST(GaussianSetTrainer, FixedSeedIsDeterministicAndVisitsEachViewOncePerEpoch) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeSmallSceneSettings(30, 12);
  const SceneOptimizationResult first = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>());
  const SceneOptimizationResult second = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>());

  EXPECT_EQ(first.gaussians().positions(), second.gaussians().positions());
  EXPECT_EQ(first.gaussians().log_scales(), second.gaussians().log_scales());
  EXPECT_EQ(first.gaussians().logit_opacities(), second.gaussians().logit_opacities());
  EXPECT_EQ(first.gaussians().sh_coefficients(), second.gaussians().sh_coefficients());
  ASSERT_EQ(first.iteration_reports().size(), second.iteration_reports().size());
  const std::size_t view_count = scene.optimization_views.size();
  std::vector<int> epoch_views;
  bool is_round_robin = true;
  for (std::size_t index = 0; index < first.iteration_reports().size(); ++index) {
    const domain::splat::IterationReport& report = first.iteration_reports()[index];
    EXPECT_EQ(report.iteration(), static_cast<int>(index));
    EXPECT_EQ(report.view_index(), second.iteration_reports()[index].view_index());
    is_round_robin = is_round_robin && report.view_index() == static_cast<int>(index % view_count);
    epoch_views.push_back(report.view_index());
    if (epoch_views.size() == view_count) {
      std::sort(epoch_views.begin(), epoch_views.end());
      for (std::size_t view = 0; view < view_count; ++view) {
        EXPECT_EQ(epoch_views[view], static_cast<int>(view));
      }
      epoch_views.clear();
    }
    EXPECT_EQ(report.photometric_loss(), second.iteration_reports()[index].photometric_loss());
    EXPECT_TRUE(std::isfinite(report.peak_signal_to_noise_ratio()));
  }
  EXPECT_FALSE(is_round_robin);
}

TEST(GaussianSetTrainer, RejectsInvalidInputs) {
  const SyntheticScene scene = MakeSyntheticScene(4, 3);
  const domain::splat::OptimizationSettings settings = MakeSmallSceneSettings(5, 4);
  EXPECT_TRUE(GaussianSetTrainer::Run(scene.truth, {}, settings,
                                      phase::test_support::MakeHostTrainingRasterizer(),
                                      std::make_shared<cache::ViewImageCache>())
                  ->failure()
                  .has_value());
  EXPECT_TRUE(GaussianSetTrainer::Run(geometry::test_support::MakeEmptySet(1),
                                      scene.optimization_views, settings,
                                      phase::test_support::MakeHostTrainingRasterizer(),
                                      std::make_shared<cache::ViewImageCache>())
                  ->failure()
                  .has_value());
  std::vector<domain::frame::OptimizationView> mismatched_views = scene.optimization_views;
  domain::frame::RenderedImage small;
  small.set_red(Eigen::MatrixXf::Zero(2, 2));
  small.set_green(Eigen::MatrixXf::Zero(2, 2));
  small.set_blue(Eigen::MatrixXf::Zero(2, 2));
  mismatched_views[0].set_image(phase::test_support::MakeCodeImage(small));
  EXPECT_EQ(GaussianSetTrainer::Run(scene.truth, mismatched_views, settings,
                                    phase::test_support::MakeHostTrainingRasterizer(),
                                    std::make_shared<cache::ViewImageCache>())
                ->failure(),
            domain::splat::SceneOptimizationFailure::kInvalidViewTarget);
  domain::splat::OptimizationSettings zero_iterations = settings;
  zero_iterations.set_max_iterations(0);
  EXPECT_TRUE(GaussianSetTrainer::Run(scene.truth, scene.optimization_views, zero_iterations,
                                      phase::test_support::MakeHostTrainingRasterizer(),
                                      std::make_shared<cache::ViewImageCache>())
                  ->failure()
                  .has_value());
}

static double RotationErrorDegrees(const domain::frame::PinholeCamera& estimate,
                                   const domain::frame::PinholeCamera& truth) {
  const Eigen::Matrix3d relative = estimate.rotation_camera_from_world().cast<double>() *
                                   truth.rotation_camera_from_world().cast<double>().transpose();
  return Eigen::AngleAxisd(relative).angle() * 180.0 / 3.14159265358979323846;
}

static Eigen::Vector3d CameraCenter(const domain::frame::PinholeCamera& camera) {
  return -camera.rotation_camera_from_world().cast<double>().transpose() *
         camera.translation_camera_from_world().cast<double>();
}

static double CenterErrorMeters(const domain::frame::PinholeCamera& estimate,
                                const domain::frame::PinholeCamera& truth) {
  return (CameraCenter(estimate) - CameraCenter(truth)).norm();
}

struct PoseErrors {
  double mean_rotation_degrees = 0.0;
  double mean_center_meters = 0.0;
};

static PoseErrors MeanPoseErrors(const std::vector<domain::frame::PinholeCamera>& estimates,
                                 const std::vector<domain::frame::OptimizationView>& truths) {
  PoseErrors errors;
  for (std::size_t view = 0; view < truths.size(); ++view) {
    errors.mean_rotation_degrees += RotationErrorDegrees(estimates[view], truths[view].camera());
    errors.mean_center_meters += CenterErrorMeters(estimates[view], truths[view].camera());
  }
  errors.mean_rotation_degrees /= static_cast<double>(truths.size());
  errors.mean_center_meters /= static_cast<double>(truths.size());
  return errors;
}

static std::vector<domain::frame::OptimizationView> PerturbCameras(
    const std::vector<domain::frame::OptimizationView>& views, std::uint32_t seed) {
  geometry::test_support::UniformSampler sampler(seed);
  std::vector<domain::frame::OptimizationView> perturbed = views;
  for (auto& view : perturbed) {
    Eigen::Vector3f axis;
    for (int component = 0; component < 3; ++component) {
      axis(component) = sampler.Sample(-1.0f, 1.0f);
    }
    axis.normalize();
    const float angle = sampler.Sample(0.5f, 1.0f) * 3.14159265f / 180.0f;
    Eigen::Vector3f direction;
    for (int component = 0; component < 3; ++component) {
      direction(component) = sampler.Sample(-1.0f, 1.0f);
    }
    direction.normalize();
    const Eigen::Vector3f center =
        CameraCenter(view.camera()).cast<float>() + sampler.Sample(0.01f, 0.02f) * direction;
    view.camera().rotation_camera_from_world() = Eigen::AngleAxisf(angle, axis).toRotationMatrix() *
                                                 view.camera().rotation_camera_from_world();
    view.camera().translation_camera_from_world() =
        -view.camera().rotation_camera_from_world() * center;
  }
  return perturbed;
}

struct PoseScene {
  static constexpr int kGaussianCount_ = 96;
  static constexpr float kLearningRate_ = 5e-4f;
  static constexpr int kJointIterationCount_ = 600;
};

class FrozenStepUpdater final : public ports::GaussianParameterUpdater {
 public:
  explicit FrozenStepUpdater(std::vector<domain::splat::OptimizationLearningRates>* learning_rates)
      : learning_rates_(learning_rates) {}

  std::string backend_name() const override { return inner_.backend_name(); }
  void Load(const domain::splat::GaussianSet& gaussians,
            const domain::splat::AdamOptimizerState& state) override {
    inner_.Load(gaussians, state);
  }
  void Step(const domain::splat::GaussianSetGradients&,
            const domain::splat::OptimizationLearningRates& learning_rates) override {
    learning_rates_->push_back(learning_rates);
  }
  void LimitShDegree(int sh_degree) override { inner_.LimitShDegree(sh_degree); }
  void ReadParameters(domain::splat::GaussianSet* gaussians) override {
    inner_.ReadParameters(gaussians);
  }
  void Read(domain::splat::GaussianSet* gaussians,
            domain::splat::AdamOptimizerState* state) override {
    inner_.Read(gaussians, state);
  }
  ports::StructureDensifyOutcome DensifyWithStructure(
      const ports::StructureDensifyRequest& request) override {
    return inner_.DensifyWithStructure(request);
  }
  void ResetOpacity(float decay) override { inner_.ResetOpacity(decay); }
  ports::StructureDensifyOutcome PruneByRemovalCost(float keep_fraction) override {
    return inner_.PruneByRemovalCost(keep_fraction);
  }
  void UpdateSmoothingFilter(const std::vector<domain::frame::PinholeCamera>& cameras) override {
    inner_.UpdateSmoothingFilter(cameras);
  }

 private:
  phase::test_support::HostGaussianParameterUpdater inner_;
  std::vector<domain::splat::OptimizationLearningRates>* learning_rates_;
};

class FrozenGaussianRasterizer final : public HostTrainingRasterizer {
 public:
  std::unique_ptr<ports::GaussianParameterUpdater> CreateGaussianParameterUpdater() override {
    return std::make_unique<FrozenStepUpdater>(&learning_rates);
  }

  std::vector<domain::splat::OptimizationLearningRates> learning_rates;
};

static domain::splat::OptimizationSettings MakeFrozenGaussianSettings(int max_iterations) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(max_iterations);
  settings.set_random_seed(7);
  return settings;
}

TEST(GaussianSetTrainer, PoseRefinementRecoversPerturbedCameras) {
  const SyntheticScene scene = MakeSyntheticScene(PoseScene::kGaussianCount_, 11);
  const std::vector<domain::frame::OptimizationView> perturbed_views =
      PerturbCameras(scene.optimization_views, 17);
  std::vector<domain::frame::PinholeCamera> perturbed_cameras;
  for (const auto& view : perturbed_views) {
    perturbed_cameras.push_back(view.camera());
  }
  const PoseErrors initial_errors = MeanPoseErrors(perturbed_cameras, scene.optimization_views);

  domain::splat::OptimizationSettings settings = MakeFrozenGaussianSettings(1800);
  settings.set_enable_pose_refinement(true);
  settings.set_pose_learning_rate(PoseScene::kLearningRate_);
  const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
  const SceneOptimizationResult result = *GaussianSetTrainer::Run(
      scene.truth, perturbed_views, settings, std::make_shared<FrozenGaussianRasterizer>(),
      std::make_shared<cache::ViewImageCache>());
  const double seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
  const PoseErrors final_errors = MeanPoseErrors(result.cameras(), scene.optimization_views);
  std::printf(
      "pose error: rotation %.4f -> %.4f deg, center %.2f -> %.2f mm over %d iterations in "
      "%.2f s\n",
      initial_errors.mean_rotation_degrees, final_errors.mean_rotation_degrees,
      1e3 * initial_errors.mean_center_meters, 1e3 * final_errors.mean_center_meters,
      settings.max_iterations(), seconds);
  RecordProperty("final_rotation_error_degrees",
                 std::to_string(final_errors.mean_rotation_degrees));
  RecordProperty("final_center_error_meters", std::to_string(final_errors.mean_center_meters));
  EXPECT_TRUE(result.gaussians().positions().isApprox(scene.truth.positions(), 1e-6f));
  EXPECT_LE(final_errors.mean_rotation_degrees, 0.3 * initial_errors.mean_rotation_degrees);
  EXPECT_LE(final_errors.mean_center_meters, 0.3 * initial_errors.mean_center_meters);
}

struct LearningRateRun {
  static constexpr int kIterations_ = 12;
};

TEST(GaussianSetTrainer, EachStepScalesThePositionRateByTheSceneScale) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const std::shared_ptr<FrozenGaussianRasterizer> rasterizer =
      std::make_shared<FrozenGaussianRasterizer>();
  GaussianSetTrainer::Run(initial, scene.optimization_views,
                          MakeFrozenGaussianSettings(LearningRateRun::kIterations_), rasterizer,
                          std::make_shared<cache::ViewImageCache>());
  std::vector<domain::frame::PinholeCamera> cameras;
  for (const auto& view : scene.optimization_views) {
    cameras.push_back(view.camera());
  }
  const float scene_scale = geometry::SceneScaleCalculatorWithCameraExtent::Run(cameras);
  ASSERT_EQ(rasterizer->learning_rates.size(),
            static_cast<std::size_t>(LearningRateRun::kIterations_));
  for (int iteration = 0; iteration < LearningRateRun::kIterations_; ++iteration) {
    SCOPED_TRACE(iteration);
    const domain::splat::OptimizationLearningRates& learning_rates =
        rasterizer->learning_rates[static_cast<std::size_t>(iteration)];
    EXPECT_EQ(learning_rates.position(),
              scene_scale * *geometry::LearningRateCalculatorWithExponentialDecay::Run(
                                GaussianSetTrainer::kPositionLearningRate_,
                                GaussianSetTrainer::kFinalPositionLearningRate_, iteration,
                                LearningRateRun::kIterations_));
    EXPECT_EQ(learning_rates.logit_opacity(), GaussianSetTrainer::kLogitOpacityLearningRate_);
    EXPECT_EQ(learning_rates.sh_rest(), GaussianSetTrainer::kShRestLearningRate_);
  }
}

TEST(GaussianSetTrainer, PoseRefinementImprovesHeldOutViewsUnderPoseNoise) {
  const std::shared_ptr<core::ports::SplatRasterizerBackend> vulkan =
      phase::test_support::MakeVulkanRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << phase::test_support::VulkanRasterizerUnavailableReason();
  }
  const SyntheticScene scene = MakeSyntheticScene(PoseScene::kGaussianCount_, 11);
  const std::vector<domain::frame::OptimizationView> perturbed_views =
      PerturbCameras(scene.optimization_views, 17);
  domain::splat::OptimizationSettings settings =
      MakeSmallSceneSettings(PoseScene::kJointIterationCount_, PoseScene::kGaussianCount_);
  settings.set_random_seed(5);
  const SceneOptimizationResult baseline = *GaussianSetTrainer::Run(
      scene.truth, perturbed_views, settings, vulkan, std::make_shared<cache::ViewImageCache>());
  settings.set_enable_pose_refinement(true);
  settings.set_pose_learning_rate(PoseScene::kLearningRate_);
  const SceneOptimizationResult refined = *GaussianSetTrainer::Run(
      scene.truth, perturbed_views, settings, phase::test_support::MakeVulkanRasterizer(),
      std::make_shared<cache::ViewImageCache>());

  const double baseline_psnr = MeanPsnr(baseline.gaussians(), scene.held_out_views);
  const double refined_psnr = MeanPsnr(refined.gaussians(), scene.held_out_views);
  const PoseErrors initial_errors = MeanPoseErrors(baseline.cameras(), scene.optimization_views);
  const PoseErrors final_errors = MeanPoseErrors(refined.cameras(), scene.optimization_views);
  RecordProperty("held_out_psnr_refinement_off_db", std::to_string(baseline_psnr));
  RecordProperty("held_out_psnr_refinement_on_db", std::to_string(refined_psnr));
  std::printf(
      "held-out PSNR: refinement off %.2f dB, on %.2f dB; pose error rotation %.4f -> %.4f deg, "
      "center %.2f -> %.2f mm\n",
      baseline_psnr, refined_psnr, initial_errors.mean_rotation_degrees,
      final_errors.mean_rotation_degrees, 1e3 * initial_errors.mean_center_meters,
      1e3 * final_errors.mean_center_meters);
  EXPECT_GT(refined_psnr, baseline_psnr + 3.0);
  EXPECT_LT(final_errors.mean_rotation_degrees, initial_errors.mean_rotation_degrees);
  EXPECT_LT(final_errors.mean_center_meters, initial_errors.mean_center_meters);
}

class StoppingProgressReporter final : public ports::ProgressReporter {
 public:
  StoppingProgressReporter(std::stop_source* stop_source, int stop_after_reports)
      : stop_source_(stop_source), stop_after_reports_(stop_after_reports) {}

  void Report(float) override {
    ++report_count_;
    if (report_count_ == stop_after_reports_) {
      stop_source_->request_stop();
    }
  }

 private:
  std::stop_source* stop_source_ = nullptr;
  int stop_after_reports_ = 0;
  int report_count_ = 0;
};

static domain::splat::OptimizationSettings MakeShortRunSettings(int max_iterations) {
  domain::splat::OptimizationSettings settings = MakeSmallSceneSettings(max_iterations, 12);
  settings.set_enable_pose_refinement(true);
  return settings;
}

static void ExpectSameGaussians(const domain::splat::GaussianSet& actual,
                                const domain::splat::GaussianSet& expected) {
  EXPECT_EQ(actual.positions(), expected.positions());
  EXPECT_EQ(actual.log_scales(), expected.log_scales());
  EXPECT_EQ(actual.rotations(), expected.rotations());
  EXPECT_EQ(actual.logit_opacities(), expected.logit_opacities());
  EXPECT_EQ(actual.sh_coefficients(), expected.sh_coefficients());
}

TEST(GaussianSetTrainer, StopRequestEndsRunWithPartialResult) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeShortRunSettings(30);
  const SceneOptimizationResult full = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>());
  EXPECT_FALSE(full.was_cancelled());
  ASSERT_EQ(full.iteration_reports().size(), 30u);

  constexpr int kCompletedIterations = 13;
  std::stop_source stop_source;
  const SceneOptimizationResult partial = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>(),
      stop_source.get_token(),
      std::make_shared<StoppingProgressReporter>(&stop_source, kCompletedIterations));
  EXPECT_TRUE(partial.was_cancelled());
  ASSERT_EQ(partial.iteration_reports().size(), static_cast<std::size_t>(kCompletedIterations));
  for (std::size_t index = 0; index < partial.iteration_reports().size(); ++index) {
    EXPECT_EQ(partial.iteration_reports()[index].iteration(), static_cast<int>(index));
    EXPECT_EQ(partial.iteration_reports()[index].photometric_loss(),
              full.iteration_reports()[index].photometric_loss());
    EXPECT_EQ(partial.iteration_reports()[index].gaussian_count(),
              full.iteration_reports()[index].gaussian_count());
  }
  EXPECT_TRUE(partial.gaussians().IsValid());
  EXPECT_EQ(partial.gaussians().size(), partial.iteration_reports().back().gaussian_count());
  EXPECT_TRUE(partial.gaussians().positions().allFinite());
  EXPECT_TRUE(partial.gaussians().sh_coefficients().allFinite());
  ASSERT_EQ(partial.cameras().size(), scene.optimization_views.size());
  for (const auto& camera : partial.cameras()) {
    EXPECT_TRUE(camera.rotation_camera_from_world().allFinite());
  }
}

TEST(GaussianSetTrainer, StopRequestedBeforeStartRunsNoIteration) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  std::stop_source stop_source;
  stop_source.request_stop();
  const std::shared_ptr<RecordingProgressReporter> reporter =
      std::make_shared<RecordingProgressReporter>();
  const SceneOptimizationResult result = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, MakeShortRunSettings(30),
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>(),
      stop_source.get_token(), reporter);
  EXPECT_TRUE(result.was_cancelled());
  EXPECT_TRUE(result.iteration_reports().empty());
  EXPECT_TRUE(reporter->fractions().empty());
  EXPECT_EQ(result.dropped_non_finite_count(), 0);
  ExpectSameGaussians(result.gaussians(), initial);
  ASSERT_EQ(result.cameras().size(), scene.optimization_views.size());
  for (std::size_t index = 0; index < result.cameras().size(); ++index) {
    EXPECT_EQ(result.cameras()[index].rotation_camera_from_world(),
              scene.optimization_views[index].camera().rotation_camera_from_world());
    EXPECT_EQ(result.cameras()[index].translation_camera_from_world(),
              scene.optimization_views[index].camera().translation_camera_from_world());
  }
}

TEST(GaussianSetTrainer, TheResultDropsTheGaussiansWithANonFiniteParameter) {
  const SyntheticScene scene = MakeSyntheticScene(5, 3);
  domain::splat::GaussianSet initial = scene.truth;
  initial.positions()(1, 0) = std::numeric_limits<float>::quiet_NaN();
  initial.logit_opacities()(2) = std::numeric_limits<float>::infinity();
  initial.sh_coefficients()(4, 1) = -std::numeric_limits<float>::infinity();
  std::stop_source stop_source;
  stop_source.request_stop();
  const SceneOptimizationResult result =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, MakeShortRunSettings(30),
                               phase::test_support::MakeHostTrainingRasterizer(),
                               std::make_shared<cache::ViewImageCache>(), stop_source.get_token());
  EXPECT_EQ(result.dropped_non_finite_count(), 3);
  ASSERT_EQ(result.gaussians().size(), 2);
  EXPECT_EQ(result.gaussians().positions().row(0), initial.positions().row(0));
  EXPECT_EQ(result.gaussians().positions().row(1), initial.positions().row(3));
  EXPECT_EQ(result.cameras().size(), scene.optimization_views.size());
}

TEST(GaussianSetTrainer, ProgressIncreasesEveryIterationAndEndsAtOne) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  constexpr int kIterations = 20;
  const std::shared_ptr<RecordingProgressReporter> reporter =
      std::make_shared<RecordingProgressReporter>();
  const SceneOptimizationResult result =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, MakeShortRunSettings(kIterations),
                               phase::test_support::MakeHostTrainingRasterizer(),
                               std::make_shared<cache::ViewImageCache>(), {}, reporter);
  EXPECT_FALSE(result.was_cancelled());
  const std::vector<float> fractions = reporter->fractions();
  ASSERT_EQ(fractions.size(), static_cast<std::size_t>(kIterations));
  EXPECT_FLOAT_EQ(fractions.front(), 1.0f / kIterations);
  for (std::size_t index = 1; index < fractions.size(); ++index) {
    EXPECT_GT(fractions[index], fractions[index - 1]) << "report " << index;
  }
  EXPECT_EQ(fractions.back(), 1.0f);
}

TEST(GaussianSetTrainer, SubReporterReceivesProgressInItsRange) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const std::shared_ptr<RecordingProgressReporter> parent =
      std::make_shared<RecordingProgressReporter>();
  GaussianSetTrainer::Run(initial, scene.optimization_views, MakeShortRunSettings(10),
                          phase::test_support::MakeHostTrainingRasterizer(),
                          std::make_shared<cache::ViewImageCache>(), {},
                          parent->GenerateSubReporter(0.5f, 1.0f));
  ASSERT_EQ(parent->fractions().size(), 10u);
  EXPECT_FLOAT_EQ(parent->fractions().front(), 0.55f);
  EXPECT_EQ(parent->fractions().back(), 1.0f);
}

TEST(GaussianSetTrainer, CancellationAndProgressDoNotChangeResult) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeShortRunSettings(25);
  const SceneOptimizationResult plain = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>());
  std::stop_source unused_stop_source;
  const SceneOptimizationResult with_null_reporter = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>(),
      unused_stop_source.get_token(), std::make_shared<ports::NullProgressReporter>());
  for (const auto* result : {&with_null_reporter}) {
    EXPECT_FALSE(result->was_cancelled());
    ExpectSameGaussians(result->gaussians(), plain.gaussians());
    ASSERT_EQ(result->iteration_reports().size(), plain.iteration_reports().size());
    for (std::size_t index = 0; index < plain.iteration_reports().size(); ++index) {
      EXPECT_EQ(result->iteration_reports()[index].photometric_loss(),
                plain.iteration_reports()[index].photometric_loss());
    }
    ASSERT_EQ(result->cameras().size(), plain.cameras().size());
    for (std::size_t index = 0; index < plain.cameras().size(); ++index) {
      EXPECT_EQ(result->cameras()[index].rotation_camera_from_world(),
                plain.cameras()[index].rotation_camera_from_world());
    }
  }
}

static void ExpectSameReports(const std::vector<domain::splat::IterationReport>& actual,
                              const std::vector<domain::splat::IterationReport>& expected) {
  ASSERT_EQ(actual.size(), expected.size());
  for (std::size_t index = 0; index < expected.size(); ++index) {
    SCOPED_TRACE(index);
    EXPECT_EQ(actual[index].iteration(), expected[index].iteration());
    EXPECT_EQ(actual[index].view_index(), expected[index].view_index());
    EXPECT_EQ(actual[index].l1_loss(), expected[index].l1_loss());
    EXPECT_EQ(actual[index].dssim_loss(), expected[index].dssim_loss());
    EXPECT_EQ(actual[index].photometric_loss(), expected[index].photometric_loss());
    EXPECT_EQ(actual[index].peak_signal_to_noise_ratio(),
              expected[index].peak_signal_to_noise_ratio());
    EXPECT_EQ(actual[index].gaussian_count(), expected[index].gaussian_count());
    EXPECT_EQ(actual[index].added_count(), expected[index].added_count());
    EXPECT_EQ(actual[index].pruned_count(), expected[index].pruned_count());
  }
}

static void ExpectSameCameras(const std::vector<domain::frame::PinholeCamera>& actual,
                              const std::vector<domain::frame::PinholeCamera>& expected) {
  ASSERT_EQ(actual.size(), expected.size());
  for (std::size_t index = 0; index < expected.size(); ++index) {
    EXPECT_EQ(actual[index].rotation_camera_from_world(),
              expected[index].rotation_camera_from_world());
    EXPECT_EQ(actual[index].translation_camera_from_world(),
              expected[index].translation_camera_from_world());
  }
}

struct RecordingRasterizer final : public HostTrainingRasterizer {
  std::string backend_name() const override { return "recording"; }

  std::optional<ports::SplatRasterizerForwardResult> Forward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    ++forward_count;
    ports::SplatRasterizerForwardResult result =
        *HostTrainingRasterizer::Forward(gaussians, camera, settings);
    last_cache_ = result.cache().get();
    last_camera_rotation_ = camera.rotation_camera_from_world();
    return result;
  }

  std::optional<domain::splat::GaussianSetGradients> Backward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const ports::SplatRasterizerCache> cache,
      const domain::frame::RenderedImage& image_gradient) override {
    ++backward_count;
    if (cache.get() != last_cache_ ||
        camera.rotation_camera_from_world() != last_camera_rotation_) {
      ++mismatched_backward_count;
    }
    return HostTrainingRasterizer::Backward(gaussians, camera, settings, std::move(cache),
                                            image_gradient);
  }

  int forward_count = 0;
  int backward_count = 0;
  int mismatched_backward_count = 0;

 private:
  const ports::SplatRasterizerCache* last_cache_ = nullptr;
  Eigen::Matrix3f last_camera_rotation_ = Eigen::Matrix3f::Zero();
};

class FailingRasterizer final : public HostTrainingRasterizer {
 public:
  std::string backend_name() const override { return "failing"; }

  std::optional<domain::splat::GaussianSetGradients> Backward(
      const domain::splat::GaussianSet&, const domain::frame::PinholeCamera&,
      const domain::splat::RenderSettings&, std::shared_ptr<const ports::SplatRasterizerCache>,
      const domain::frame::RenderedImage&) override {
    throw std::runtime_error("GPU command buffer failed.");
  }
};

TEST(GaussianSetTrainer, EveryRenderAndGradientGoesThroughTheRasterizer) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeShortRunSettings(30);
  const std::shared_ptr<RecordingRasterizer> rasterizer = std::make_shared<RecordingRasterizer>();
  const SceneOptimizationResult recorded =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, settings, rasterizer,
                               std::make_shared<cache::ViewImageCache>(), {},
                               std::make_shared<ports::NullProgressReporter>());
  EXPECT_EQ(rasterizer->forward_count, 30);
  EXPECT_EQ(rasterizer->backward_count, 30);
  EXPECT_EQ(rasterizer->mismatched_backward_count, 0);
  const SceneOptimizationResult legacy = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>());
  ExpectSameGaussians(recorded.gaussians(), legacy.gaussians());
  ExpectSameReports(recorded.iteration_reports(), legacy.iteration_reports());
}

TEST(GaussianSetTrainer, RasterizerFailuresPropagate) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  EXPECT_THROW(GaussianSetTrainer::Run(initial, scene.optimization_views, MakeShortRunSettings(5),
                                       std::make_shared<FailingRasterizer>(),
                                       std::make_shared<cache::ViewImageCache>(), {},
                                       std::make_shared<ports::NullProgressReporter>()),
               std::runtime_error);
}

class FailingStepUpdater final : public ports::GaussianParameterUpdater {
 public:
  FailingStepUpdater(std::unique_ptr<ports::GaussianParameterUpdater> inner, int fail_at)
      : inner_(std::move(inner)), fail_at_(fail_at) {}

  std::string backend_name() const override { return inner_->backend_name(); }
  void Load(const domain::splat::GaussianSet& gaussians,
            const domain::splat::AdamOptimizerState& state) override {
    inner_->Load(gaussians, state);
  }
  void Step(const domain::splat::GaussianSetGradients& gradients,
            const domain::splat::OptimizationLearningRates& learning_rates) override {
    if (step_count_++ == fail_at_) {
      throw std::runtime_error("The parameter update failed.");
    }
    inner_->Step(gradients, learning_rates);
  }
  void LimitShDegree(int sh_degree) override { inner_->LimitShDegree(sh_degree); }
  void ReadParameters(domain::splat::GaussianSet* gaussians) override {
    inner_->ReadParameters(gaussians);
  }
  void Read(domain::splat::GaussianSet* gaussians,
            domain::splat::AdamOptimizerState* state) override {
    inner_->Read(gaussians, state);
  }
  ports::StructureDensifyOutcome DensifyWithStructure(
      const ports::StructureDensifyRequest& request) override {
    return inner_->DensifyWithStructure(request);
  }
  void ResetOpacity(float decay) override { inner_->ResetOpacity(decay); }
  ports::StructureDensifyOutcome PruneByRemovalCost(float keep_fraction) override {
    return inner_->PruneByRemovalCost(keep_fraction);
  }
  void UpdateSmoothingFilter(const std::vector<domain::frame::PinholeCamera>& cameras) override {
    inner_->UpdateSmoothingFilter(cameras);
  }

 private:
  std::unique_ptr<ports::GaussianParameterUpdater> inner_;
  int fail_at_;
  int step_count_ = 0;
};

struct FaultInjectingRasterizer final : public HostTrainingRasterizer {
  enum class Fault { kResourceExhausted, kNoGradients, kRuntimeError, kUpdateError };

  FaultInjectingRasterizer(Fault fault, int fail_at,
                           domain::splat::SplatRasterizerMemoryBudget budget = {})
      : fault_(fault), fail_at_(fail_at), budget_(budget) {}

  std::string backend_name() const override { return "fault_injecting"; }
  domain::splat::SplatRasterizerMemoryBudget memory_budget() const override { return budget_; }
  void ReleaseCachedMemory() override { ++release_count; }

  std::unique_ptr<ports::GaussianParameterUpdater> CreateGaussianParameterUpdater() override {
    std::unique_ptr<ports::GaussianParameterUpdater> updater =
        HostTrainingRasterizer::CreateGaussianParameterUpdater();
    if (fault_ != Fault::kUpdateError) {
      return updater;
    }
    return std::make_unique<FailingStepUpdater>(std::move(updater), fail_at_);
  }

  std::optional<domain::splat::GaussianSetGradients> Backward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const ports::SplatRasterizerCache> cache,
      const domain::frame::RenderedImage& image_gradient) override {
    const int call = backward_count_++;
    if (call == fail_at_ && fault_ == Fault::kResourceExhausted) {
      throw ports::SplatRasterizerResourceExhaustedError(
          "The test rasterizer needs 9000 MiB of GPU memory.", std::size_t{9000} << 20,
          std::size_t{8000} << 20);
    }
    if (call == fail_at_ && fault_ == Fault::kRuntimeError) {
      throw std::runtime_error("GPU command buffer failed.");
    }
    if (call == fail_at_ && fault_ == Fault::kNoGradients) {
      return std::nullopt;
    }
    return HostTrainingRasterizer::Backward(gaussians, camera, settings, std::move(cache),
                                            image_gradient);
  }

  int release_count = 0;

 private:
  Fault fault_;
  int fail_at_;
  domain::splat::SplatRasterizerMemoryBudget budget_;
  int backward_count_ = 0;
};

static SceneOptimizationResult RunCancelledAfter(
    const domain::splat::GaussianSet& initial,
    const std::vector<domain::frame::OptimizationView>& views,
    const domain::splat::OptimizationSettings& settings, int completed) {
  std::stop_source stop_source;
  if (completed == 0) {
    stop_source.request_stop();
  }
  return *GaussianSetTrainer::Run(
      initial, views, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>(), stop_source.get_token(),
      std::make_shared<StoppingProgressReporter>(&stop_source, completed));
}

TEST(GaussianSetTrainer, OutOfMemoryAdoptsTheLastCompletedIteration) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeShortRunSettings(30);
  constexpr int kCompletedIterations = 17;
  const std::shared_ptr<FaultInjectingRasterizer> rasterizer =
      std::make_shared<FaultInjectingRasterizer>(
          FaultInjectingRasterizer::Fault::kResourceExhausted, kCompletedIterations);
  const SceneOptimizationResult partial =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, settings, rasterizer,
                               std::make_shared<cache::ViewImageCache>(), {},
                               std::make_shared<ports::NullProgressReporter>());
  EXPECT_EQ(partial.stop(), SceneOptimizationStop::kResourceExhausted);
  EXPECT_EQ(rasterizer->release_count, 1);
  EXPECT_FALSE(partial.was_cancelled());
  EXPECT_NE(partial.stop_message().find("9000 MiB"), std::string::npos);

  const SceneOptimizationResult reference =
      RunCancelledAfter(initial, scene.optimization_views, settings, kCompletedIterations);
  ASSERT_EQ(reference.iteration_reports().size(), static_cast<std::size_t>(kCompletedIterations));
  ExpectSameGaussians(partial.gaussians(), reference.gaussians());
  ExpectSameReports(partial.iteration_reports(), reference.iteration_reports());
  ExpectSameCameras(partial.cameras(), reference.cameras());
}

TEST(GaussianSetTrainer, OutOfMemoryInTheFirstIterationReturnsTheInitialSet) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const SceneOptimizationResult partial =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, MakeShortRunSettings(30),
                               std::make_shared<FaultInjectingRasterizer>(
                                   FaultInjectingRasterizer::Fault::kResourceExhausted, 0),
                               std::make_shared<cache::ViewImageCache>(), {},
                               std::make_shared<ports::NullProgressReporter>());
  EXPECT_EQ(partial.stop(), SceneOptimizationStop::kResourceExhausted);
  EXPECT_TRUE(partial.iteration_reports().empty());
  ExpectSameGaussians(partial.gaussians(), initial);
}

TEST(GaussianSetTrainer, AFailureDuringTheUpdateEndsTheRunWithItsError) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const std::shared_ptr<FaultInjectingRasterizer> rasterizer =
      std::make_shared<FaultInjectingRasterizer>(FaultInjectingRasterizer::Fault::kUpdateError, 13);
  try {
    GaussianSetTrainer::Run(initial, scene.optimization_views, MakeShortRunSettings(30), rasterizer,
                            std::make_shared<cache::ViewImageCache>(), {},
                            std::make_shared<ports::NullProgressReporter>());
    FAIL() << "an update failure must end the run";
  } catch (const std::runtime_error& error) {
    EXPECT_EQ(std::string(error.what()), "The parameter update failed.");
  }
  EXPECT_EQ(rasterizer->release_count, 1);
}

TEST(GaussianSetTrainer, AMissingGradientAbortsTheRun) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeShortRunSettings(30);
  const std::shared_ptr<FaultInjectingRasterizer> rasterizer =
      std::make_shared<FaultInjectingRasterizer>(FaultInjectingRasterizer::Fault::kNoGradients, 13);
  const std::shared_ptr<SceneOptimizationResult> aborted =
      GaussianSetTrainer::Run(initial, scene.optimization_views, settings, rasterizer,
                              std::make_shared<cache::ViewImageCache>(), {},
                              std::make_shared<ports::NullProgressReporter>());
  ASSERT_NE(aborted, nullptr);
  EXPECT_EQ(aborted->stop(), SceneOptimizationStop::kAborted);
  EXPECT_EQ(aborted->failure(),
            domain::splat::SceneOptimizationFailure::kRasterizationCacheMismatch);
  EXPECT_TRUE(aborted->iteration_reports().empty());
  EXPECT_EQ(aborted->gaussians().size(), 0);
  EXPECT_EQ(rasterizer->release_count, 1);
}

TEST(GaussianSetTrainer, MemoryCheckCapsGrowthAtTheSuggestedGaussianCount) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  domain::splat::OptimizationSettings settings = MakeShortRunSettings(30);
  settings.set_max_gaussian_count(2000);
  const geometry::OptimizationMemoryEstimate estimate =
      geometry::OptimizationMemoryEstimateCalculator::Run(initial, scene.optimization_views,
                                                          settings);
  ASSERT_EQ(estimate.gaussian_count(), 2000u);
  const std::size_t budget = estimate.RequiredBytesAt(20, true);

  const SceneOptimizationResult unchecked = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>());
  EXPECT_EQ(unchecked.memory_budget_bytes(), 0u);
  EXPECT_TRUE(unchecked.warnings().empty());
  EXPECT_EQ(unchecked.effective_max_gaussian_count(), 2000);

  settings.set_memory_budget_bytes(budget);
  const SceneOptimizationResult warned = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>());
  ASSERT_EQ(warned.warnings().size(), 1u);
  EXPECT_NE(warned.warnings()[0].find("at most 20 fits"), std::string::npos)
      << warned.warnings()[0];
  EXPECT_EQ(warned.effective_max_gaussian_count(), 20);
  EXPECT_EQ(warned.suggested_max_gaussian_count(), 20u);
  EXPECT_LE(warned.gaussians().size(), 20);

  settings.set_memory_budget_bytes(0);
  domain::splat::SplatRasterizerMemoryBudget device_budget;
  device_budget.set_bytes(estimate.RequiredBytesAt(20, false));
  const SceneOptimizationResult from_rasterizer = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      std::make_shared<FaultInjectingRasterizer>(
          FaultInjectingRasterizer::Fault::kResourceExhausted, -1, device_budget),
      std::make_shared<cache::ViewImageCache>(), {},
      std::make_shared<ports::NullProgressReporter>());
  EXPECT_EQ(from_rasterizer.memory_budget_bytes(), device_budget.bytes());
  EXPECT_FALSE(from_rasterizer.memory_budget_covers_host());
  EXPECT_EQ(from_rasterizer.effective_max_gaussian_count(),
            static_cast<int>(from_rasterizer.suggested_max_gaussian_count()));
  EXPECT_LT(from_rasterizer.effective_max_gaussian_count(), 2000);

  settings.set_memory_budget_bytes(estimate.RequiredBytesAt(2000, true));
  const SceneOptimizationResult ample = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>());
  EXPECT_TRUE(ample.warnings().empty());
  EXPECT_EQ(ample.effective_max_gaussian_count(), 2000);
}

TEST(GaussianSetTrainer, ADeviceErrorInTheGradientsEndsTheRunWithItsError) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  try {
    GaussianSetTrainer::Run(initial, scene.optimization_views, MakeShortRunSettings(30),
                            std::make_shared<FaultInjectingRasterizer>(
                                FaultInjectingRasterizer::Fault::kRuntimeError, 13),
                            std::make_shared<cache::ViewImageCache>(), {},
                            std::make_shared<ports::NullProgressReporter>());
    FAIL() << "a device error must end the run";
  } catch (const std::runtime_error& error) {
    EXPECT_EQ(std::string(error.what()), "GPU command buffer failed.");
  }
}

struct RecordingIterationReporter final : public ports::OptimizationProgressReporter {
  void ReportSnapshot(std::shared_ptr<const domain::splat::GaussianSet>, int) override {}
  void Report(float fraction) override { fractions.push_back(fraction); }
  void ReportIteration(const domain::splat::IterationReport& report, int max_iterations) override {
    reports.push_back(report);
    last_max_iterations = max_iterations;
  }

  std::vector<float> fractions;
  std::vector<domain::splat::IterationReport> reports;
  int last_max_iterations = 0;
};

TEST(GaussianSetTrainer, AnIterationReporterReceivesEveryIterationReport) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const std::shared_ptr<RecordingIterationReporter> reporter =
      std::make_shared<RecordingIterationReporter>();
  const SceneOptimizationResult result =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, MakeShortRunSettings(12),
                               phase::test_support::MakeHostTrainingRasterizer(),
                               std::make_shared<cache::ViewImageCache>(), {}, reporter);
  ASSERT_EQ(reporter->reports.size(), 12u);
  EXPECT_EQ(reporter->fractions.size(), 12u);
  EXPECT_EQ(reporter->last_max_iterations, 12);
  for (std::size_t index = 0; index < reporter->reports.size(); ++index) {
    EXPECT_EQ(reporter->reports[index].iteration(), static_cast<int>(index));
    EXPECT_EQ(reporter->reports[index].gaussian_count(),
              result.iteration_reports()[index].gaussian_count());
  }
}

struct MaskScene {
  static constexpr int kImageWidth_ = 48;
  static constexpr int kImageHeight_ = 36;
  static constexpr int kCameraCount_ = 6;
};

static domain::frame::PinholeCamera MakeMaskSceneCamera(int index) {
  domain::frame::PinholeCamera camera =
      geometry::test_support::MakeCamera(MaskScene::kImageWidth_, MaskScene::kImageHeight_, 45.0f);
  const float angle = 6.283185307f * static_cast<float>(index) / MaskScene::kCameraCount_;
  const Eigen::Vector3f center(3.0f * std::cos(angle), 3.0f * std::sin(angle), 1.0f);
  const Eigen::Vector3f forward = (-center).normalized();
  const Eigen::Vector3f right = forward.cross(Eigen::Vector3f::UnitZ()).normalized();
  const Eigen::Vector3f down = forward.cross(right);
  camera.rotation_camera_from_world().row(0) = right.transpose();
  camera.rotation_camera_from_world().row(1) = down.transpose();
  camera.rotation_camera_from_world().row(2) = forward.transpose();
  camera.translation_camera_from_world() = -camera.rotation_camera_from_world() * center;
  return camera;
}

static domain::splat::GaussianSet MakeMaskSceneTruth(int count, std::uint32_t seed) {
  geometry::test_support::UniformSampler sampler(seed);
  domain::splat::GaussianSet gaussians = geometry::test_support::MakeEmptySet(0);
  for (int index = 0; index < count; ++index) {
    Eigen::Vector3f position;
    for (int axis = 0; axis < 3; ++axis) {
      position(axis) = sampler.Sample(-0.6f, 0.6f);
    }
    Eigen::Vector3f color;
    for (int channel = 0; channel < 3; ++channel) {
      color(channel) = sampler.Sample(0.1f, 0.9f);
    }
    const float scale = sampler.Sample(0.08f, 0.15f);
    const float opacity = sampler.Sample(0.6f, 0.9f);
    geometry::test_support::AppendGaussian(&gaussians, position, scale, opacity, color);
  }
  return gaussians;
}

static domain::splat::GaussianSet MakeMaskSceneInitialization(
    const domain::splat::GaussianSet& truth, std::uint32_t seed) {
  geometry::test_support::UniformSampler sampler(seed);
  domain::splat::GaussianSet gaussians = geometry::test_support::MakeEmptySet(truth.sh_degree());
  for (Eigen::Index row = 0; row < truth.size(); ++row) {
    Eigen::Vector3f jitter;
    for (int axis = 0; axis < 3; ++axis) {
      jitter(axis) = sampler.Sample(-0.25f, 0.25f);
    }
    geometry::test_support::AppendGaussian(&gaussians,
                                           truth.positions().row(row).transpose() + jitter, 0.12f,
                                           0.5f, Eigen::Vector3f::Constant(0.5f));
  }
  return gaussians;
}

static std::vector<domain::frame::OptimizationView> MakeMaskSceneViews(
    const domain::splat::GaussianSet& truth) {
  std::vector<domain::frame::OptimizationView> views;
  for (int index = 0; index < MaskScene::kCameraCount_; ++index) {
    domain::frame::OptimizationView view;
    view.set_camera(MakeMaskSceneCamera(index));
    domain::splat::RenderSettings settings;
    settings.set_image_width(MaskScene::kImageWidth_);
    settings.set_image_height(MaskScene::kImageHeight_);
    view.set_image(phase::test_support::MakeCodeImage(
        *geometry::SplatForwardRasterizerWithSorting::Run(truth, view.camera(), settings)));
    views.push_back(view);
  }
  return views;
}

static domain::splat::OptimizationSettings MakeMaskSceneSettings(int iterations) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(iterations);
  settings.set_random_seed(7);
  return settings;
}

static bool IsSameSet(const domain::splat::GaussianSet& a, const domain::splat::GaussianSet& b) {
  return a.positions() == b.positions() && a.log_scales() == b.log_scales() &&
         a.rotations() == b.rotations() && a.logit_opacities() == b.logit_opacities() &&
         a.sh_coefficients() == b.sh_coefficients();
}

TEST(GaussianSetTrainer, MaskedTargetContentDoesNotChangeTheResult) {
  const domain::splat::GaussianSet truth = MakeMaskSceneTruth(12, 3);
  const domain::splat::GaussianSet initial = MakeMaskSceneInitialization(truth, 4);
  std::vector<domain::frame::OptimizationView> masked = MakeMaskSceneViews(truth);
  for (std::size_t index = 0; index < masked.size(); ++index) {
    masked[index].set_loss_weight(domain::frame::LossWeightPlane::Constant(
        MaskScene::kImageHeight_, MaskScene::kImageWidth_, index % 2 == 0 ? 0 : 255));
  }
  std::vector<domain::frame::OptimizationView> corrupted = masked;
  for (std::size_t index = 0; index < corrupted.size(); index += 2) {
    domain::frame::RgbImage codes = *corrupted[index].image().codes();
    std::vector<std::uint8_t>& pixels = codes.pixels();
    for (std::size_t pixel = 0; pixel < pixels.size();
         pixel += domain::frame::RgbImage::kChannelCount_) {
      pixels[pixel] = 255;
      pixels[pixel + 1] = 0;
    }
    corrupted[index].image().set_codes(
        std::make_shared<const domain::frame::RgbImage>(std::move(codes)));
  }
  const domain::splat::OptimizationSettings settings = MakeMaskSceneSettings(40);
  const SceneOptimizationResult a = *GaussianSetTrainer::Run(
      initial, masked, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>());
  const SceneOptimizationResult b = *GaussianSetTrainer::Run(
      initial, corrupted, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>());
  EXPECT_TRUE(IsSameSet(a.gaussians(), b.gaussians()));
  std::vector<domain::frame::OptimizationView> unmasked = corrupted;
  for (auto& view : unmasked) {
    view.loss_weight().resize(0, 0);
  }
  const SceneOptimizationResult c = *GaussianSetTrainer::Run(
      initial, unmasked, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>());
  EXPECT_FALSE(IsSameSet(a.gaussians(), c.gaussians()));
}

TEST(GaussianSetTrainer, AFullWeightMaskIsBitIdenticalToNoMask) {
  const domain::splat::GaussianSet truth = MakeMaskSceneTruth(12, 5);
  const domain::splat::GaussianSet initial = MakeMaskSceneInitialization(truth, 6);
  const std::vector<domain::frame::OptimizationView> plain = MakeMaskSceneViews(truth);
  std::vector<domain::frame::OptimizationView> weighted = plain;
  for (auto& view : weighted) {
    view.set_loss_weight(domain::frame::LossWeightPlane::Constant(MaskScene::kImageHeight_,
                                                                  MaskScene::kImageWidth_, 255));
  }
  const domain::splat::OptimizationSettings settings = MakeMaskSceneSettings(30);
  const SceneOptimizationResult a = *GaussianSetTrainer::Run(
      initial, plain, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>());
  const SceneOptimizationResult b = *GaussianSetTrainer::Run(
      initial, weighted, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>());
  EXPECT_TRUE(IsSameSet(a.gaussians(), b.gaussians()));
}

TEST(GaussianSetTrainer, RejectsMisSizedWeights) {
  const domain::splat::GaussianSet truth = MakeMaskSceneTruth(4, 9);
  std::vector<domain::frame::OptimizationView> views = MakeMaskSceneViews(truth);
  const domain::splat::OptimizationSettings settings = MakeMaskSceneSettings(2);
  views[1].set_loss_weight(domain::frame::LossWeightPlane::Constant(
      MaskScene::kImageHeight_, MaskScene::kImageWidth_ - 1, 255));
  EXPECT_EQ(GaussianSetTrainer::Run(truth, views, settings,
                                    phase::test_support::MakeHostTrainingRasterizer(),
                                    std::make_shared<cache::ViewImageCache>())
                ->failure(),
            domain::splat::SceneOptimizationFailure::kInvalidLossWeight);
}

struct SizeRecordingRasterizer final : public HostTrainingRasterizer {
  std::string backend_name() const override { return "size_recording"; }

  std::optional<ports::SplatRasterizerForwardResult> Forward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    widths.push_back(camera.width());
    return HostTrainingRasterizer::Forward(gaussians, camera, settings);
  }

  std::vector<int> widths;
};

TEST(GaussianSetTrainer, ResolutionScheduleRendersReducedSizesBeforeTheFullOne) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeShortRunSettings(30);
  const std::shared_ptr<SizeRecordingRasterizer> rasterizer =
      std::make_shared<SizeRecordingRasterizer>();
  const SceneOptimizationResult result =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, settings, rasterizer,
                               std::make_shared<cache::ViewImageCache>(), {},
                               std::make_shared<ports::NullProgressReporter>());
  ASSERT_TRUE(result.gaussians().IsValid());
  ASSERT_EQ(result.iteration_reports().size(), 30u);
  ASSERT_EQ(rasterizer->widths.size(), 30u);
  const int full_width = scene.optimization_views.front().camera().width();
  EXPECT_LT(rasterizer->widths[0], full_width);
  EXPECT_EQ(rasterizer->widths[15], full_width);
  EXPECT_EQ(rasterizer->widths[29], full_width);
  EXPECT_TRUE(std::is_sorted(rasterizer->widths.begin(), rasterizer->widths.end()));
  for (const auto& camera : result.cameras()) {
    EXPECT_EQ(camera.width(), full_width);
  }
}

class DensifyingParameterUpdater final : public ports::GaussianParameterUpdater {
 public:
  struct Calls {
    std::vector<ports::StructureDensifyRequest> requests;
    int reset_count = 0;
    std::vector<float> keep_fractions;
  };

  explicit DensifyingParameterUpdater(Calls* calls) : calls_(calls) {}

  std::string backend_name() const override { return "densifying"; }
  void Load(const domain::splat::GaussianSet& gaussians,
            const domain::splat::AdamOptimizerState&) override {
    count_ = static_cast<int>(gaussians.size());
  }
  void Step(const domain::splat::GaussianSetGradients&,
            const domain::splat::OptimizationLearningRates&) override {}
  void LimitShDegree(int) override {}
  void ReadParameters(domain::splat::GaussianSet*) override {}
  void Read(domain::splat::GaussianSet*, domain::splat::AdamOptimizerState*) override {}
  ports::StructureDensifyOutcome DensifyWithStructure(
      const ports::StructureDensifyRequest& request) override {
    calls_->requests.push_back(request);
    ports::StructureDensifyOutcome outcome;
    outcome.set_gaussian_count(count_);
    outcome.set_added_count(kChangedRows_);
    outcome.set_pruned_count(kChangedRows_);
    return outcome;
  }
  void ResetOpacity(float) override { ++calls_->reset_count; }
  ports::StructureDensifyOutcome PruneByRemovalCost(float keep_fraction) override {
    calls_->keep_fractions.push_back(keep_fraction);
    ports::StructureDensifyOutcome outcome;
    outcome.set_gaussian_count(count_);
    outcome.set_pruned_count(kChangedRows_);
    return outcome;
  }
  void UpdateSmoothingFilter(const std::vector<domain::frame::PinholeCamera>&) override {}

  static constexpr int kChangedRows_ = 2;

 private:
  Calls* calls_;
  int count_ = 0;
};

class DensifyingRasterizer final : public HostTrainingRasterizer {
 public:
  explicit DensifyingRasterizer(domain::splat::SplatRasterizerMemoryBudget budget = {},
                                double entries_per_gaussian = 0.0, int missing_gradient_at = -1)
      : budget_(budget), missing_gradient_at_(missing_gradient_at) {
    workload_.set_max_tile_entries_per_gaussian(entries_per_gaussian);
  }

  std::string backend_name() const override { return "densifying"; }
  domain::splat::SplatRasterizerMemoryBudget memory_budget() const override { return budget_; }
  ports::SplatRasterizerWorkload last_workload() const override { return workload_; }
  std::unique_ptr<ports::GaussianParameterUpdater> CreateGaussianParameterUpdater() override {
    return std::make_unique<DensifyingParameterUpdater>(&calls);
  }
  bool BindResidentParameters(ports::GaussianParameterUpdater* updater) override {
    return updater != nullptr;
  }
  std::optional<domain::splat::GaussianSetGradients> Backward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const ports::SplatRasterizerCache> cache,
      const domain::frame::RenderedImage& image_gradient) override {
    if (backward_count_++ == missing_gradient_at_) {
      return std::nullopt;
    }
    return HostTrainingRasterizer::Backward(gaussians, camera, settings, std::move(cache),
                                            image_gradient);
  }

  DensifyingParameterUpdater::Calls calls;

 private:
  domain::splat::SplatRasterizerMemoryBudget budget_;
  ports::SplatRasterizerWorkload workload_;
  int missing_gradient_at_;
  int backward_count_ = 0;
};

struct DensificationTestValues {
  static constexpr float kDenseScale_ = 0.001f;
  static constexpr float kMinOpacity_ = 0.005f;
  static constexpr float kKeepFraction_ = 0.75f;
};

TEST(GaussianSetTrainer, DensificationFollowsTheStructureSchedule) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeSmallSceneSettings(300, 40);
  const std::shared_ptr<DensifyingRasterizer> rasterizer = std::make_shared<DensifyingRasterizer>();
  const SceneOptimizationResult result =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, settings, rasterizer,
                               std::make_shared<cache::ViewImageCache>(), {},
                               std::make_shared<ports::NullProgressReporter>());
  ASSERT_EQ(result.stop(), SceneOptimizationStop::kCompleted);
  ASSERT_EQ(result.iteration_reports().size(), 300u);
  std::vector<domain::frame::PinholeCamera> cameras;
  for (const auto& view : scene.optimization_views) {
    cameras.push_back(view.camera());
  }
  const float scene_scale = geometry::SceneScaleCalculatorWithCameraExtent::Run(cameras);
  std::size_t tick = 0;
  int reset_count = 0;
  int removal_prune_count = 0;
  for (const auto& report : result.iteration_reports()) {
    SCOPED_TRACE(report.iteration());
    const geometry::StructureDensificationEvents events =
        geometry::StructureDensificationScheduleCalculator::Run(settings, report.iteration());
    reset_count += events.resets_opacity() ? 1 : 0;
    if (events.prunes_by_removal_cost()) {
      ++removal_prune_count;
      EXPECT_EQ(report.added_count(), 0);
      EXPECT_EQ(report.pruned_count(), DensifyingParameterUpdater::kChangedRows_);
      continue;
    }
    if (!events.densifies()) {
      EXPECT_EQ(report.added_count(), 0);
      EXPECT_EQ(report.pruned_count(), 0);
      continue;
    }
    EXPECT_EQ(report.added_count(), DensifyingParameterUpdater::kChangedRows_);
    EXPECT_EQ(report.pruned_count(), DensifyingParameterUpdater::kChangedRows_);
    ASSERT_LT(tick, rasterizer->calls.requests.size());
    const ports::StructureDensifyRequest& request = rasterizer->calls.requests[tick++];
    EXPECT_EQ(request.is_structure_tick(), events.is_structure_tick());
    EXPECT_EQ(request.max_gaussian_count(), 40);
    EXPECT_FLOAT_EQ(request.min_opacity(), events.is_structure_tick()
                                               ? IterationGradientEvaluator::kStructureMinOpacity_
                                               : DensificationTestValues::kMinOpacity_);
    EXPECT_FLOAT_EQ(request.dense_scale(), DensificationTestValues::kDenseScale_ * scene_scale);
    EXPECT_EQ(request.big_scale() > 0.0f, events.prunes_big_splats());
  }
  EXPECT_GT(tick, 0u);
  EXPECT_EQ(tick, rasterizer->calls.requests.size());
  EXPECT_EQ(rasterizer->calls.reset_count, reset_count);
  EXPECT_EQ(removal_prune_count, 1);
  EXPECT_EQ(rasterizer->calls.keep_fractions,
            std::vector<float>{DensificationTestValues::kKeepFraction_});
  EXPECT_EQ(result.gaussians().size(), initial.size());
}

TEST(GaussianSetTrainer, ZeroCapacityCapsDensificationAtTheInitialCount) {
  const SyntheticScene scene = MakeSyntheticScene(8, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const std::shared_ptr<DensifyingRasterizer> rasterizer = std::make_shared<DensifyingRasterizer>();
  GaussianSetTrainer::Run(initial, scene.optimization_views, MakeSmallSceneSettings(60, 0),
                          rasterizer, std::make_shared<cache::ViewImageCache>(), {},
                          std::make_shared<ports::NullProgressReporter>());
  ASSERT_FALSE(rasterizer->calls.requests.empty());
  for (const auto& request : rasterizer->calls.requests) {
    EXPECT_EQ(request.max_gaussian_count(), static_cast<int>(initial.size()));
  }
}

TEST(GaussianSetTrainer, GrowthCheckCapsGrowthFromTheMeasuredWorkload) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  domain::splat::OptimizationSettings settings = MakeShortRunSettings(30);
  settings.set_max_gaussian_count(2000);
  const geometry::OptimizationMemoryBackend backend;
  domain::splat::SplatRasterizerMemoryBudget budget;
  budget.set_bytes(geometry::OptimizationMemoryEstimateCalculator::Run(
                       initial, scene.optimization_views, settings, backend)
                       .RequiredBytesAt(2000, false));

  const std::shared_ptr<DensifyingRasterizer> warned_rasterizer =
      std::make_shared<DensifyingRasterizer>(budget, 4000.0);
  const SceneOptimizationResult warned =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, settings, warned_rasterizer,
                               std::make_shared<cache::ViewImageCache>(), {},
                               std::make_shared<ports::NullProgressReporter>());
  EXPECT_EQ(warned.stop(), SceneOptimizationStop::kCompleted);
  ASSERT_EQ(warned.warnings().size(), 1u);
  EXPECT_NE(warned.warnings()[0].find("Before growing to 2000"), std::string::npos)
      << warned.warnings()[0];
  EXPECT_NE(warned.warnings()[0].find("4000 tile entries per Gaussian"), std::string::npos);
  EXPECT_GT(warned.suggested_max_gaussian_count(), 0u);
  EXPECT_LT(warned.suggested_max_gaussian_count(), 2000u);
  EXPECT_EQ(warned.effective_max_gaussian_count(),
            static_cast<int>(warned.suggested_max_gaussian_count()));
  ASSERT_FALSE(warned_rasterizer->calls.requests.empty());
  EXPECT_EQ(warned_rasterizer->calls.requests.back().max_gaussian_count(),
            warned.effective_max_gaussian_count());

  const std::shared_ptr<DensifyingRasterizer> quiet_rasterizer =
      std::make_shared<DensifyingRasterizer>(budget, 8.0);
  const SceneOptimizationResult quiet =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, settings, quiet_rasterizer,
                               std::make_shared<cache::ViewImageCache>(), {},
                               std::make_shared<ports::NullProgressReporter>());
  EXPECT_TRUE(quiet.warnings().empty());
  EXPECT_EQ(quiet.effective_max_gaussian_count(), 2000);
}

TEST(GaussianSetTrainer, AnAbortedRunKeepsOnlyTheMemoryAdvice) {
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  domain::splat::OptimizationSettings settings = MakeShortRunSettings(30);
  settings.set_max_gaussian_count(2000);
  const geometry::OptimizationMemoryBackend backend;
  domain::splat::SplatRasterizerMemoryBudget budget;
  budget.set_bytes(geometry::OptimizationMemoryEstimateCalculator::Run(
                       initial, scene.optimization_views, settings, backend)
                       .RequiredBytesAt(2000, false));
  int first_densify = 0;
  while (first_densify < settings.max_iterations() &&
         !geometry::StructureDensificationScheduleCalculator::Run(settings, first_densify)
              .densifies()) {
    ++first_densify;
  }
  const int missing_gradient_at = first_densify + 1;
  ASSERT_LT(missing_gradient_at, settings.max_iterations());

  const SceneOptimizationResult aborted = *GaussianSetTrainer::Run(
      initial, scene.optimization_views, settings,
      std::make_shared<DensifyingRasterizer>(budget, 4000.0, missing_gradient_at),
      std::make_shared<cache::ViewImageCache>(), {},
      std::make_shared<ports::NullProgressReporter>());
  EXPECT_EQ(aborted.stop(), SceneOptimizationStop::kAborted);
  ASSERT_EQ(aborted.warnings().size(), 1u);
  EXPECT_NE(aborted.warnings()[0].find("Before growing to 2000"), std::string::npos)
      << aborted.warnings()[0];
  EXPECT_GT(aborted.suggested_max_gaussian_count(), 0u);
  EXPECT_LT(aborted.suggested_max_gaussian_count(), 2000u);
  EXPECT_EQ(aborted.gaussians().size(), 0);
  EXPECT_TRUE(aborted.cameras().empty());
}

TEST(GaussianSetTrainer, OnVulkanDensificationGrowsTheSetAndTheRemovalCostPruneKeepsThreeQuarters) {
  const std::shared_ptr<core::ports::SplatRasterizerBackend> vulkan =
      phase::test_support::MakeVulkanRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << phase::test_support::VulkanRasterizerUnavailableReason();
  }
  const SyntheticScene scene = MakeSyntheticScene(12, 3);
  const domain::splat::GaussianSet initial = MakeDegradedInitialization(scene.truth, 2, 4);
  const domain::splat::OptimizationSettings settings = MakeSmallSceneSettings(300, 40);
  const SceneOptimizationResult result =
      *GaussianSetTrainer::Run(initial, scene.optimization_views, settings, vulkan,
                               std::make_shared<cache::ViewImageCache>());
  ASSERT_EQ(result.stop(), SceneOptimizationStop::kCompleted);
  ASSERT_EQ(result.iteration_reports().size(), 300u);
  int added = 0;
  int largest = static_cast<int>(initial.size());
  int removal_prunes = 0;
  for (std::size_t index = 1; index < result.iteration_reports().size(); ++index) {
    const domain::splat::IterationReport& report = result.iteration_reports()[index];
    added += report.added_count();
    largest = std::max(largest, report.gaussian_count());
    EXPECT_LE(report.gaussian_count(), 40);
    if (geometry::StructureDensificationScheduleCalculator::Run(settings, report.iteration())
            .prunes_by_removal_cost()) {
      ++removal_prunes;
      const int before = result.iteration_reports()[index - 1].gaussian_count();
      EXPECT_LT(report.gaussian_count(), before);
      EXPECT_GE(report.gaussian_count(),
                static_cast<int>(DensificationTestValues::kKeepFraction_ * before));
    }
  }
  EXPECT_GT(added, 0);
  EXPECT_GT(largest, static_cast<int>(initial.size()));
  EXPECT_EQ(removal_prunes, 1);
  EXPECT_EQ(result.gaussians().size(), result.iteration_reports().back().gaussian_count());
}

}  // namespace phase::core::module
