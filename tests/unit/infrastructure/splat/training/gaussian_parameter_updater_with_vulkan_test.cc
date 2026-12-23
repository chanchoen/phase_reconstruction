#include "infrastructure/splat/training/gaussian_parameter_updater_with_vulkan.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <vector>

#include "core/geometry/filtering/gaussian_set_row_selector.h"
#include "core/geometry/optimization/structure_densification_schedule_calculator.h"
#include "core/geometry/splatting/smoothing_filter_bake_calculator.h"
#include "core/module/reconstruction/training/gaussian_set_trainer.h"
#include "core/module/reconstruction/training/scene_optimization_test_support.h"
#include "core/ports/common/null_progress_reporter.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "core/ports/reconstruction/splat_rasterizer_resource_exhausted_error.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/optimization_settings.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/splat/training/splat_rasterizer_with_vulkan.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"
#include "infrastructure/vulkan/vulkan_test_support.h"
#include "test_support/code_view_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"

namespace phase::infrastructure::splat {
using domain::splat::AdamOptimizerState;
using domain::splat::GaussianSetGradients;
using domain::splat::OptimizationLearningRates;

static std::shared_ptr<vulkan::VulkanDevice> SharedContext() {
  static const std::shared_ptr<vulkan::VulkanDevice> device =
      vulkan::test_support::CreateValidatedVulkanDevice(vulkan::VulkanDeviceOptions{}).device;
  return device;
}

static domain::splat::GaussianSet MakeRandomSet(int count, int sh_degree, std::uint32_t seed) {
  test_support::UniformSampler sampler(seed);
  domain::splat::GaussianSet gaussians;
  gaussians.set_sh_degree(sh_degree);
  const int sh_columns = 3 * (sh_degree + 1) * (sh_degree + 1);
  gaussians.positions().resize(count, 3);
  gaussians.log_scales().resize(count, 3);
  gaussians.rotations().resize(count, 4);
  gaussians.logit_opacities().resize(count);
  gaussians.sh_coefficients().resize(count, sh_columns);
  for (int row = 0; row < count; ++row) {
    for (int axis = 0; axis < 3; ++axis) {
      gaussians.positions()(row, axis) = sampler.Sample(-1.0f, 1.0f);
      gaussians.log_scales()(row, axis) = sampler.Sample(-4.0f, -1.0f);
    }
    for (int axis = 0; axis < 4; ++axis) {
      gaussians.rotations()(row, axis) = sampler.Sample(-1.0f, 1.0f);
    }
    gaussians.rotations().row(row).normalize();
    gaussians.logit_opacities()(row) = sampler.Sample(-7.0f, 3.0f);
    for (int column = 0; column < sh_columns; ++column) {
      gaussians.sh_coefficients()(row, column) = sampler.Sample(-0.5f, 0.5f);
    }
  }
  return gaussians;
}

static GaussianSetGradients MakeRandomGradients(const domain::splat::GaussianSet& gaussians,
                                                std::uint32_t seed) {
  test_support::UniformSampler sampler(seed);
  GaussianSetGradients gradients;
  const Eigen::Index count = gaussians.size();
  gradients.positions().resize(count, 3);
  gradients.log_scales().resize(count, 3);
  gradients.rotations().resize(count, 4);
  gradients.logit_opacities().resize(count);
  gradients.sh_coefficients().resize(count, gaussians.sh_coefficients().cols());
  for (auto* field : {&gradients.positions(), &gradients.log_scales(), &gradients.rotations(),
                      &gradients.sh_coefficients()}) {
    for (Eigen::Index col = 0; col < field->cols(); ++col) {
      for (Eigen::Index row = 0; row < field->rows(); ++row) {
        (*field)(row, col) = sampler.Sample(-1e-4f, 1e-4f);
      }
    }
  }
  Eigen::VectorXf& logit_opacities = gradients.logit_opacities();
  for (Eigen::Index row = 0; row < count; ++row) {
    logit_opacities(row) = sampler.Sample(-1e-4f, 1e-4f);
  }
  gradients.positions()(0, 0) = 0.0f;
  gradients.sh_coefficients()(count - 1, 0) = 0.0f;
  return gradients;
}

static bool IsBitIdentical(const domain::splat::GaussianSet& left,
                           const domain::splat::GaussianSet& right) {
  return left.positions() == right.positions() && left.log_scales() == right.log_scales() &&
         left.rotations() == right.rotations() &&
         left.logit_opacities() == right.logit_opacities() &&
         left.sh_coefficients() == right.sh_coefficients() && left.sh_degree() == right.sh_degree();
}

static OptimizationLearningRates MakeLearningRates() {
  OptimizationLearningRates rates;
  rates.set_position(1e-3f);
  return rates;
}

static Eigen::MatrixXf RoundedToBFloat16(const Eigen::MatrixXf& values) {
  return values.unaryExpr([](float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    bits = ((bits + 0x7fffu + ((bits >> 16u) & 1u)) >> 16u) << 16u;
    float rounded = 0.0f;
    std::memcpy(&rounded, &bits, sizeof(bits));
    return rounded;
  });
}

TEST(GaussianParameterUpdaterWithVulkan, LoadAndReadRoundTripExactly) {
  if (SharedContext() == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  GaussianParameterUpdaterWithVulkan updater(SharedContext());
  EXPECT_EQ(updater.backend_name(), "vulkan");
  const domain::splat::GaussianSet gaussians = MakeRandomSet(33, 2, 27u);
  updater.Load(gaussians, AdamOptimizerState{});
  domain::splat::GaussianSet read;
  AdamOptimizerState state;
  state.set_step_count(99);
  updater.Read(&read, &state);
  EXPECT_TRUE(IsBitIdentical(read, gaussians));
  EXPECT_FALSE(state.IsStarted());
  EXPECT_EQ(state.step_count(), 0);

  AdamOptimizerState started;
  const domain::splat::GaussianSet other = MakeRandomSet(33, 2, 28u);
  started.first_moments().set_positions(other.positions());
  started.first_moments().set_log_scales(other.log_scales());
  started.first_moments().set_rotations(other.rotations());
  started.first_moments().set_logit_opacities(other.logit_opacities());
  started.first_moments().set_sh_coefficients(other.sh_coefficients());
  started.set_second_moments(started.first_moments());
  started.second_moments().positions().array() += 1.0f;
  started.set_step_count(7);
  updater.Load(gaussians, started);
  updater.Read(&read, &state);
  EXPECT_TRUE(IsBitIdentical(read, gaussians));
  EXPECT_EQ(state.step_count(), 7);
  EXPECT_TRUE(state.first_moments().sh_coefficients() ==
              RoundedToBFloat16(started.first_moments().sh_coefficients()));
  EXPECT_TRUE(state.second_moments().positions() ==
              RoundedToBFloat16(started.second_moments().positions()));
  domain::splat::GaussianSet parameters_only;
  updater.ReadParameters(&parameters_only);
  EXPECT_TRUE(IsBitIdentical(parameters_only, gaussians));
}

TEST(GaussianParameterUpdaterWithVulkan, GradientBufferHoldsTheViewDirectionAtShDegreeZero) {
  if (SharedContext() == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  constexpr int kCount = 4096;
  GaussianParameterUpdaterWithVulkan updater(SharedContext());
  updater.Load(MakeRandomSet(kCount, 0, 31u), AdamOptimizerState{});
  const VulkanResidentGaussians* resident = updater.resident_gaussians();
  ASSERT_NE(resident, nullptr);
  ASSERT_NE(resident->gradients(), nullptr);
  const std::size_t column_count = VulkanResidentGaussians::kViewDirectionColumn_ +
                                   VulkanResidentGaussians::kViewDirectionColumnCount_;
  EXPECT_GE(resident->gradients()->byte_count(), column_count * kCount * sizeof(float));
}

TEST(GaussianParameterUpdaterWithVulkan, RejectsMisuse) {
  EXPECT_THROW(GaussianParameterUpdaterWithVulkan(nullptr), std::invalid_argument);
  if (SharedContext() == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  GaussianParameterUpdaterWithVulkan updater(SharedContext());
  const domain::splat::GaussianSet gaussians = MakeRandomSet(10, 0, 47u);
  const GaussianSetGradients gradients = MakeRandomGradients(gaussians, 48u);
  domain::splat::GaussianSet read;
  EXPECT_THROW(updater.Step(gradients, MakeLearningRates()), std::logic_error);
  EXPECT_THROW(updater.ResetOpacity(0.1f), std::logic_error);
  EXPECT_THROW(updater.ReadParameters(&read), std::logic_error);
  EXPECT_THROW(updater.Load(domain::splat::GaussianSet{}, AdamOptimizerState{}),
               std::invalid_argument);
  updater.Load(gaussians, AdamOptimizerState{});
  EXPECT_THROW(updater.Step(gradients, MakeLearningRates()), std::invalid_argument)
      << "the update reads only the gradients the bound rasterizer left on the device";
  const GaussianSetGradients wrong = MakeRandomGradients(MakeRandomSet(11, 0, 49u), 50u);
  EXPECT_THROW(updater.Step(wrong, MakeLearningRates()), std::invalid_argument);
  EXPECT_THROW(updater.ResetOpacity(0.0f), std::invalid_argument);
  EXPECT_THROW(updater.ReadParameters(nullptr), std::invalid_argument);
  AdamOptimizerState mismatched;
  mismatched.first_moments().set_positions(Eigen::MatrixXf::Zero(3, 3));
  EXPECT_THROW(updater.Load(gaussians, mismatched), std::invalid_argument);
}

static domain::frame::PinholeCamera MakeSmoothingCamera(float distance, float focal,
                                                        bool looks_away) {
  domain::frame::PinholeCamera camera;
  camera.set_width(100);
  camera.set_height(80);
  camera.set_fx(focal);
  camera.set_fy(0.5f * focal);
  camera.set_cx(50.0f);
  camera.set_cy(40.0f);
  if (looks_away) {
    camera.rotation_camera_from_world() = Eigen::Vector3f(1.0f, -1.0f, -1.0f).asDiagonal();
  }
  camera.translation_camera_from_world() = Eigen::Vector3f(0.0f, 0.0f, distance);
  return camera;
}

static std::vector<float> ExpectedSmoothingVariances(
    const domain::splat::GaussianSet& gaussians,
    const std::vector<domain::frame::PinholeCamera>& cameras) {
  std::vector<float> variances;
  for (Eigen::Index row = 0; row < gaussians.size(); ++row) {
    double finest = -1.0;
    for (const auto& camera : cameras) {
      const Eigen::Vector3d point = camera.rotation_camera_from_world().cast<double>() *
                                        gaussians.positions().row(row).transpose().cast<double>() +
                                    camera.translation_camera_from_world().cast<double>();
      if (!(point.z() > 0.01)) {
        continue;
      }
      const double x = camera.fx() * point.x() / point.z() + camera.cx();
      const double y = camera.fy() * point.y() / point.z() + camera.cy();
      const double width = camera.width();
      const double height = camera.height();
      if (x < -0.15 * width || x > 1.15 * width || y < -0.15 * height || y > 1.15 * height) {
        continue;
      }
      const double interval = point.z() / std::max(camera.fx(), camera.fy());
      finest = finest < 0.0 ? interval : std::min(finest, interval);
    }
    variances.push_back(finest > 0.0 ? static_cast<float>(0.2 * finest * finest) : 0.0f);
  }
  return variances;
}

static void ExpectNearlyEqualSets(const domain::splat::GaussianSet& expected,
                                  const domain::splat::GaussianSet& actual) {
  ASSERT_EQ(actual.size(), expected.size());
  EXPECT_EQ(actual.positions(), expected.positions());
  EXPECT_EQ(actual.rotations(), expected.rotations());
  EXPECT_EQ(actual.sh_coefficients(), expected.sh_coefficients());
  EXPECT_LE((actual.log_scales() - expected.log_scales()).cwiseAbs().maxCoeff(), 1e-5f);
  EXPECT_LE((actual.logit_opacities() - expected.logit_opacities()).cwiseAbs().maxCoeff(), 1e-4f);
}

TEST(GaussianParameterUpdaterWithVulkan, SmoothingFilterFollowsTheFinestCameraAndIsReadBaked) {
  if (SharedContext() == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  domain::splat::GaussianSet gaussians = MakeRandomSet(64, 1, 71u);
  gaussians.positions().row(63) = Eigen::RowVector3f(100.0f, 0.0f, 0.0f);
  const std::vector<domain::frame::PinholeCamera> cameras = {
      MakeSmoothingCamera(4.0f, 100.0f, false), MakeSmoothingCamera(8.0f, 900.0f, false),
      MakeSmoothingCamera(-10.0f, 2000.0f, true)};
  const std::vector<float> variances = ExpectedSmoothingVariances(gaussians, cameras);
  EXPECT_EQ(variances.back(), 0.0f) << "no camera sees the last center";
  const std::size_t far_seen = static_cast<std::size_t>(
      std::count_if(variances.begin(), variances.end() - 1,
                    [](float variance) { return variance < 0.2f * 0.012f * 0.012f; }));
  EXPECT_GT(far_seen, 0u);
  EXPECT_LT(far_seen, variances.size() - 1);
  domain::splat::GaussianSet expected = gaussians;
  core::geometry::SmoothingFilterBakeCalculator::Run(variances, &expected);

  GaussianParameterUpdaterWithVulkan updater(SharedContext());
  updater.Load(gaussians, AdamOptimizerState{});
  domain::splat::GaussianSet read;
  updater.ReadParameters(&read);
  EXPECT_TRUE(IsBitIdentical(read, gaussians)) << "a loaded set has no filter";
  updater.UpdateSmoothingFilter(cameras);
  updater.ReadParameters(&read);
  ExpectNearlyEqualSets(expected, read);

  core::ports::StructureDensifyRequest request;
  request.set_gradient_threshold(1.0f);
  request.set_min_opacity(0.1f);
  const core::ports::StructureDensifyOutcome outcome = updater.DensifyWithStructure(request);
  ASSERT_GT(outcome.pruned_count(), 0);
  std::vector<Eigen::Index> kept;
  for (Eigen::Index row = 0; row < gaussians.size(); ++row) {
    if (1.0f / (1.0f + std::exp(-gaussians.logit_opacities()(row))) >= 0.1f) {
      kept.push_back(row);
    }
  }
  ASSERT_EQ(static_cast<std::size_t>(outcome.gaussian_count()), kept.size());
  updater.ReadParameters(&read);
  ExpectNearlyEqualSets(core::geometry::GaussianSetRowSelector::Select(expected, kept), read);
  EXPECT_THROW(updater.UpdateSmoothingFilter({}), std::invalid_argument);
}

static domain::frame::PinholeCamera MakeRingCamera(int index, int count) {
  domain::frame::PinholeCamera camera = test_support::MakeCamera(64, 48, 60.0f);
  const float angle = 6.283185307f * static_cast<float>(index) / static_cast<float>(count);
  const Eigen::Vector3f center(3.0f * std::cos(angle), 3.0f * std::sin(angle), 1.2f);
  const Eigen::Vector3f forward = (-center).normalized();
  const Eigen::Vector3f right = forward.cross(Eigen::Vector3f::UnitZ()).normalized();
  const Eigen::Vector3f down = forward.cross(right);
  camera.rotation_camera_from_world().row(0) = right.transpose();
  camera.rotation_camera_from_world().row(1) = down.transpose();
  camera.rotation_camera_from_world().row(2) = forward.transpose();
  camera.translation_camera_from_world() = -camera.rotation_camera_from_world() * center;
  return camera;
}

struct TrajectoryScene {
  domain::splat::GaussianSet initial;
  std::vector<domain::frame::OptimizationView> views;
};

static TrajectoryScene MakeTrajectoryScene() {
  test_support::UniformSampler sampler(311u);
  domain::splat::GaussianSet truth = test_support::MakeEmptySet(1);
  for (int index = 0; index < 48; ++index) {
    const float x = sampler.Sample(-0.7f, 0.7f);
    const float y = sampler.Sample(-0.7f, 0.7f);
    const float z = sampler.Sample(-0.4f, 0.4f);
    const float red = sampler.Sample(0.1f, 0.9f);
    const float green = sampler.Sample(0.1f, 0.9f);
    const float blue = sampler.Sample(0.1f, 0.9f);
    const float scale = sampler.Sample(0.06f, 0.16f);
    const float opacity = sampler.Sample(0.6f, 0.9f);
    test_support::AppendGaussian(&truth, Eigen::Vector3f(x, y, z), scale, opacity,
                                 Eigen::Vector3f(red, green, blue));
  }
  TrajectoryScene scene;
  for (int index = 0; index < 4; ++index) {
    domain::frame::OptimizationView view;
    view.set_camera(MakeRingCamera(index, 4));
    domain::splat::RenderSettings settings;
    settings.set_image_width(view.camera().width());
    settings.set_image_height(view.camera().height());
    view.image() = phase::test_support::MakeCodeImage(
        *core::geometry::SplatForwardRasterizerWithSorting::Run(truth, view.camera(), settings));
    scene.views.push_back(view);
  }
  scene.initial = truth;
  for (Eigen::Index row = 0; row < scene.initial.size(); ++row) {
    for (int axis = 0; axis < 3; ++axis) {
      scene.initial.positions()(row, axis) += sampler.Sample(-0.05f, 0.05f);
      scene.initial.sh_coefficients()(row, axis) += sampler.Sample(-0.8f, 0.8f);
    }
    scene.initial.log_scales().row(row).array() += sampler.Sample(-0.3f, 0.3f);
  }
  return scene;
}

static domain::splat::OptimizationSettings MakeTrajectorySettings() {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(60);
  settings.set_max_gaussian_count(56);
  settings.set_random_seed(5);
  return settings;
}

TEST(GaussianParameterUpdaterWithVulkan, ResidentTrainingIsBitIdenticalAcrossRuns) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SplatRasterizerWithVulkan::Create();
  if (vulkan == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  const TrajectoryScene scene = MakeTrajectoryScene();
  domain::splat::OptimizationSettings settings = MakeTrajectorySettings();
  settings.set_max_iterations(200);
  const core::module::SceneOptimizationResult first = *core::module::GaussianSetTrainer::Run(
      scene.initial, scene.views, settings, vulkan, std::make_shared<core::cache::ViewImageCache>(),
      {}, std::make_shared<core::ports::NullProgressReporter>());
  const core::module::SceneOptimizationResult second = *core::module::GaussianSetTrainer::Run(
      scene.initial, scene.views, settings, vulkan, std::make_shared<core::cache::ViewImageCache>(),
      {}, std::make_shared<core::ports::NullProgressReporter>());
  const std::vector<domain::splat::IterationReport>& first_reports = first.iteration_reports();
  const std::vector<domain::splat::IterationReport>& second_reports = second.iteration_reports();
  ASSERT_EQ(first_reports.size(), second_reports.size());
  for (std::size_t index = 0; index < first_reports.size(); ++index) {
    EXPECT_EQ(first_reports[index].photometric_loss(), second_reports[index].photometric_loss())
        << "iteration " << index;
    EXPECT_EQ(first_reports[index].gaussian_count(), second_reports[index].gaussian_count());
  }
  EXPECT_TRUE(IsBitIdentical(first.gaussians(), second.gaussians()));
}

TEST(GaussianParameterUpdaterWithVulkan, ResidentTrainingDensifiesWithinTheCapAndPrunesByCost) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SplatRasterizerWithVulkan::Create();
  if (vulkan == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  const TrajectoryScene scene = MakeTrajectoryScene();
  domain::splat::OptimizationSettings settings = MakeTrajectorySettings();
  settings.set_max_iterations(300);
  settings.set_max_gaussian_count(64);
  const core::module::SceneOptimizationResult result = *core::module::GaussianSetTrainer::Run(
      scene.initial, scene.views, settings, vulkan, std::make_shared<core::cache::ViewImageCache>(),
      {}, std::make_shared<core::ports::NullProgressReporter>());
  ASSERT_EQ(result.stop(), core::module::SceneOptimizationStop::kCompleted);
  const std::vector<domain::splat::IterationReport>& reports = result.iteration_reports();
  ASSERT_EQ(reports.size(), 300u);
  int added = 0;
  int cost_pruned = 0;
  int count = static_cast<int>(scene.initial.size());
  for (const auto& report : reports) {
    added += report.added_count();
    EXPECT_EQ(report.gaussian_count(), count + report.added_count() - report.pruned_count())
        << "iteration " << report.iteration();
    EXPECT_LE(report.gaussian_count(), settings.max_gaussian_count());
    if (core::geometry::StructureDensificationScheduleCalculator::Run(settings, report.iteration())
            .prunes_by_removal_cost()) {
      cost_pruned += report.pruned_count();
      EXPECT_GE(report.gaussian_count(), static_cast<int>(std::ceil(0.75 * count)));
    }
    count = report.gaussian_count();
  }
  EXPECT_GT(added, 0);
  EXPECT_GT(cost_pruned, 0);
  const domain::splat::GaussianSet& gaussians = result.gaussians();
  EXPECT_EQ(gaussians.size(), count);
  EXPECT_TRUE(gaussians.IsValid());
  EXPECT_TRUE(gaussians.positions().allFinite());
}

TEST(GaussianParameterUpdaterWithVulkan, ARasterizerBindsOnlyTheUpdatersOfItsDevice) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SplatRasterizerWithVulkan::Create();
  if (vulkan == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  GaussianParameterUpdaterWithVulkan foreign(std::shared_ptr<vulkan::VulkanDevice>(
      vulkan::VulkanDevice::Create(vulkan::VulkanDeviceOptions{})));
  EXPECT_FALSE(vulkan->BindResidentParameters(&foreign));
  EXPECT_TRUE(vulkan->BindResidentParameters(nullptr));
  std::unique_ptr<core::ports::GaussianParameterUpdater> own =
      vulkan->CreateGaussianParameterUpdater();
  EXPECT_TRUE(vulkan->BindResidentParameters(own.get()));
  EXPECT_TRUE(vulkan->BindResidentParameters(nullptr));
}

class FailingStepUpdater final : public core::ports::GaussianParameterUpdater {
 public:
  FailingStepUpdater(std::unique_ptr<core::ports::GaussianParameterUpdater> inner, int failing_step)
      : inner_(std::move(inner)), failing_step_(failing_step) {}

  core::ports::GaussianParameterUpdater* inner() const { return inner_.get(); }

  std::string backend_name() const override { return inner_->backend_name(); }
  void Load(const domain::splat::GaussianSet& gaussians,
            const domain::splat::AdamOptimizerState& state) override {
    inner_->Load(gaussians, state);
  }
  void Step(const GaussianSetGradients& gradients,
            const OptimizationLearningRates& rates) override {
    if (++step_count_ == failing_step_) {
      throw std::runtime_error("Injected device failure in the Adam step.");
    }
    inner_->Step(gradients, rates);
  }
  void LimitShDegree(int sh_degree) override { inner_->LimitShDegree(sh_degree); }
  void ReadParameters(domain::splat::GaussianSet* gaussians) override {
    inner_->ReadParameters(gaussians);
  }
  void Read(domain::splat::GaussianSet* gaussians, AdamOptimizerState* state) override {
    inner_->Read(gaussians, state);
  }
  core::ports::StructureDensifyOutcome DensifyWithStructure(
      const core::ports::StructureDensifyRequest& request) override {
    return inner_->DensifyWithStructure(request);
  }
  void ResetOpacity(float decay) override { inner_->ResetOpacity(decay); }
  core::ports::StructureDensifyOutcome PruneByRemovalCost(float keep_fraction) override {
    return inner_->PruneByRemovalCost(keep_fraction);
  }
  void UpdateSmoothingFilter(const std::vector<domain::frame::PinholeCamera>& cameras) override {
    inner_->UpdateSmoothingFilter(cameras);
  }

 private:
  std::unique_ptr<core::ports::GaussianParameterUpdater> inner_;
  int failing_step_;
  int step_count_ = 0;
};

class FaultInjectingVulkanRasterizer final : public core::ports::SplatTrainingRasterizer {
 public:
  std::optional<core::ports::SplatRasterizerForwardResult> ForwardGiven(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return Forward(gaussians, camera, settings);
  }
  FaultInjectingVulkanRasterizer(std::shared_ptr<SplatRasterizerWithVulkan> vulkan,
                                 int failing_backward, int failing_step)
      : vulkan_(std::move(vulkan)),
        failing_backward_(failing_backward),
        failing_step_(failing_step) {}

  std::string backend_name() const override { return vulkan_->backend_name(); }
  domain::splat::SplatRasterizerMemoryBudget memory_budget() const override {
    return vulkan_->memory_budget();
  }
  core::ports::SplatRasterizerWorkload last_workload() const override {
    return vulkan_->last_workload();
  }
  void ReleaseCachedMemory() override { vulkan_->ReleaseCachedMemory(); }
  std::unique_ptr<core::ports::PhotometricLossCalculator> CreatePhotometricLossCalculator()
      override {
    return vulkan_->CreatePhotometricLossCalculator();
  }
  std::unique_ptr<core::ports::GaussianParameterUpdater> CreateGaussianParameterUpdater() override {
    return std::make_unique<FailingStepUpdater>(vulkan_->CreateGaussianParameterUpdater(),
                                                failing_step_);
  }
  bool BindResidentParameters(core::ports::GaussianParameterUpdater* updater) override {
    FailingStepUpdater* failing = dynamic_cast<FailingStepUpdater*>(updater);
    return vulkan_->BindResidentParameters(failing == nullptr ? updater : failing->inner());
  }
  std::optional<core::ports::SplatRasterizerForwardResult> Forward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return vulkan_->Forward(gaussians, camera, settings);
  }
  std::optional<core::ports::SplatRasterizerForwardResult> ForwardOnDevice(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return vulkan_->ForwardOnDevice(gaussians, camera, settings);
  }
  std::optional<core::ports::SplatRasterizerLossAndBackwardResult> LossAndBackward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
      const domain::frame::RgbImage& codes,
      const domain::frame::LossWeightPlane& loss_weight) override {
    if (++backward_count_ == failing_backward_) {
      throw core::ports::SplatRasterizerResourceExhaustedError(
          "Injected Vulkan allocation failure.", std::size_t{2} << 30, std::size_t{1} << 30);
    }
    return vulkan_->LossAndBackward(gaussians, camera, settings, std::move(cache), codes,
                                    loss_weight);
  }

 private:
  std::shared_ptr<SplatRasterizerWithVulkan> vulkan_;
  int failing_backward_;
  int failing_step_;
  int backward_count_ = 0;
};

class StopAfterIterations final : public core::ports::ProgressReporter {
 public:
  StopAfterIterations(std::stop_source source, int iterations, int total)
      : source_(std::move(source)), iterations_(iterations), total_(total) {}

  void Report(float fraction) override {
    if (fraction >= static_cast<float>(iterations_) / static_cast<float>(total_) - 1e-6f) {
      source_.request_stop();
    }
  }

 private:
  std::stop_source source_;
  int iterations_;
  int total_;
};

static core::module::SceneOptimizationResult RunBoundUntilStopped(
    const TrajectoryScene& scene, const domain::splat::OptimizationSettings& settings,
    int iterations) {
  std::stop_source source;
  return *core::module::GaussianSetTrainer::Run(
      scene.initial, scene.views, settings,
      std::make_shared<FaultInjectingVulkanRasterizer>(SplatRasterizerWithVulkan::Create(), 0, 0),
      std::make_shared<core::cache::ViewImageCache>(), source.get_token(),
      std::make_shared<StopAfterIterations>(source, iterations, settings.max_iterations()));
}

TEST(GaussianParameterUpdaterWithVulkan, FailuresWhileResidentEndTheRunAtTheLastIteration) {
  if (SharedContext() == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  const TrajectoryScene scene = MakeTrajectoryScene();
  const domain::splat::OptimizationSettings settings = MakeTrajectorySettings();

  const core::module::SceneOptimizationResult exhausted = *core::module::GaussianSetTrainer::Run(
      scene.initial, scene.views, settings,
      std::make_shared<FaultInjectingVulkanRasterizer>(SplatRasterizerWithVulkan::Create(), 17, 0),
      std::make_shared<core::cache::ViewImageCache>(), {},
      std::make_shared<core::ports::NullProgressReporter>());
  EXPECT_EQ(exhausted.stop(), core::module::SceneOptimizationStop::kResourceExhausted);
  EXPECT_EQ(exhausted.iteration_reports().size(), 16u);
  const core::module::SceneOptimizationResult cancelled_16 =
      RunBoundUntilStopped(scene, settings, 16);
  EXPECT_EQ(cancelled_16.stop(), core::module::SceneOptimizationStop::kCancelled);
  ASSERT_EQ(cancelled_16.iteration_reports().size(), 16u);
  EXPECT_TRUE(IsBitIdentical(exhausted.gaussians(), cancelled_16.gaussians()));
  EXPECT_TRUE(exhausted.gaussians().IsValid());

  EXPECT_THROW(
      core::module::GaussianSetTrainer::Run(scene.initial, scene.views, settings,
                                            std::make_shared<FaultInjectingVulkanRasterizer>(
                                                SplatRasterizerWithVulkan::Create(), 0, 13),
                                            std::make_shared<core::cache::ViewImageCache>(), {},
                                            std::make_shared<core::ports::NullProgressReporter>()),
      std::runtime_error)
      << "a failed Adam step ends the run with its error";
}

}  // namespace phase::infrastructure::splat
