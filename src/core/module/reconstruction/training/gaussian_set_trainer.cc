#include "core/module/reconstruction/training/gaussian_set_trainer.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/filtering/gaussian_set_row_selector.h"
#include "core/geometry/optimization/learning_rate_calculator_with_exponential_decay.h"
#include "core/geometry/optimization/scene_scale_calculator_with_camera_extent.h"
#include "core/geometry/optimization/structure_densification_schedule_calculator.h"
#include "core/module/reconstruction/training/camera_pose_stepper.h"
#include "core/module/reconstruction/training/device_parameter_loader.h"
#include "core/module/reconstruction/training/gaussian_mirror_synchronizer.h"
#include "core/module/reconstruction/training/gaussian_parameter_stepper.h"
#include "core/module/reconstruction/training/initial_memory_budget_checker.h"
#include "core/module/reconstruction/training/iteration_stop.h"
#include "core/module/reconstruction/training/optimization_iteration_recoverer.h"
#include "core/module/reconstruction/training/optimization_iteration_reporter.h"
#include "core/module/reconstruction/training/resident_parameter_binder.h"
#include "core/module/reconstruction/training/splat_rasterizer_memory_releaser.h"
#include "core/ports/reconstruction/splat_rasterizer_resource_exhausted_error.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::module {

std::shared_ptr<SceneOptimizationResult> GaussianSetTrainer::Run(
    const domain::splat::GaussianSet& initial_gaussians,
    const std::vector<domain::frame::OptimizationView>& views,
    const domain::splat::OptimizationSettings& settings,
    std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
    std::shared_ptr<cache::ViewImageCache> view_image_cache, std::stop_token stop_token,
    std::shared_ptr<ports::ProgressReporter> progress_reporter,
    ports::OptimizationProgressReporter* explicit_iteration_reporter) {
  std::shared_ptr<SceneOptimizationResult> result = std::make_shared<SceneOptimizationResult>();
  result->set_failure(FindInputFailure(initial_gaussians, views, settings));
  if (result->failure().has_value()) {
    result->set_stop(SceneOptimizationStop::kAborted);
    return result;
  }
  GaussianSetTrainer optimizer(initial_gaussians, views, settings, std::move(rasterizer),
                               std::move(view_image_cache));
  optimizer.ApplyMemoryBudget(initial_gaussians, result.get());
  optimizer.OptimizeAndReleaseMemory(
      CreateObservers(std::move(stop_token), progress_reporter, explicit_iteration_reporter),
      result.get());
  return result;
}

void GaussianSetTrainer::OptimizeAndReleaseMemory(const OptimizationRunObservers& observers,
                                                  SceneOptimizationResult* result) {
  try {
    Optimize(observers, result);
  } catch (...) {
    SplatRasterizerMemoryReleaser::Run(*rasterizer_);
    throw;
  }
  SplatRasterizerMemoryReleaser::Run(*rasterizer_);
}

void GaussianSetTrainer::Optimize(const OptimizationRunObservers& observers,
                                  SceneOptimizationResult* result) {
  RunIterations(observers, result);
  CollectResult(result);
}

std::optional<domain::splat::SceneOptimizationFailure> GaussianSetTrainer::FindInputFailure(
    const domain::splat::GaussianSet& initial_gaussians,
    const std::vector<domain::frame::OptimizationView>& views,
    const domain::splat::OptimizationSettings& settings) {
  if (!initial_gaussians.IsValid() || initial_gaussians.size() == 0) {
    return domain::splat::SceneOptimizationFailure::kInvalidInitialGaussians;
  }
  if (views.empty()) {
    return domain::splat::SceneOptimizationFailure::kNoViews;
  }
  for (const auto& view : views) {
    const std::optional<domain::splat::SceneOptimizationFailure> view_failure =
        FindViewFailure(view);
    if (view_failure.has_value()) {
      return view_failure;
    }
  }
  if (!IsValidSettings(settings)) {
    return domain::splat::SceneOptimizationFailure::kSettingsOutOfRange;
  }
  return std::nullopt;
}

std::optional<domain::splat::SceneOptimizationFailure> GaussianSetTrainer::FindViewFailure(
    const domain::frame::OptimizationView& view) {
  const domain::frame::PinholeCamera& camera = view.camera();
  const Eigen::Index height = camera.height();
  const Eigen::Index width = camera.width();
  const bool target_matches =
      view.image().HasSize(static_cast<int>(width), static_cast<int>(height));
  if (!camera.IsValid() || !target_matches) {
    return domain::splat::SceneOptimizationFailure::kInvalidViewTarget;
  }
  const domain::frame::LossWeightPlane& loss_weight = view.loss_weight();
  const bool weight_matches =
      loss_weight.size() == 0 || (loss_weight.rows() == height && loss_weight.cols() == width);
  if (!weight_matches) {
    return domain::splat::SceneOptimizationFailure::kInvalidLossWeight;
  }
  return std::nullopt;
}

bool GaussianSetTrainer::IsValidSettings(const domain::splat::OptimizationSettings& settings) {
  return settings.max_iterations() > 0 && settings.max_gaussian_count() >= 0 &&
         settings.max_sh_degree() >= 0 &&
         settings.max_sh_degree() <= domain::splat::GaussianSet::kMaxShDegree_ &&
         settings.pose_learning_rate() >= 0.0f && std::isfinite(settings.pose_learning_rate());
}

GaussianSetTrainer::GaussianSetTrainer(const domain::splat::GaussianSet& initial_gaussians,
                                       const std::vector<domain::frame::OptimizationView>& views,
                                       const domain::splat::OptimizationSettings& settings,
                                       std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
                                       std::shared_ptr<cache::ViewImageCache> view_image_cache)
    : views_(views),
      settings_(settings),
      rasterizer_(std::move(rasterizer)),
      view_image_cache_(std::move(view_image_cache)),
      parameters_(CreateParameters(initial_gaussians, views)),
      random_engine_(settings.random_seed()),
      view_scheduler_(static_cast<int>(views.size()), settings.random_seed()),
      scene_scale_(geometry::SceneScaleCalculatorWithCameraExtent::Run(parameters_.cameras())),
      gradient_calculator_(views, settings, rasterizer_, view_image_cache_, &gradient_failure_),
      step_state_(CreateStepState(*rasterizer_)),
      growth_memory_checker_(views, settings, *rasterizer_, *view_image_cache_) {}

GaussianTrainingParameters GaussianSetTrainer::CreateParameters(
    const domain::splat::GaussianSet& initial_gaussians,
    const std::vector<domain::frame::OptimizationView>& views) {
  GaussianTrainingParameters parameters;
  parameters.gaussians() = initial_gaussians;
  parameters.pose_states().resize(views.size());
  parameters.cameras().reserve(views.size());
  for (const auto& view : views) {
    parameters.cameras().push_back(view.camera());
  }
  return parameters;
}

GaussianParameterStepState GaussianSetTrainer::CreateStepState(
    ports::SplatTrainingRasterizer& rasterizer) {
  GaussianParameterStepState step_state;
  step_state.set_device_updater(rasterizer.CreateGaussianParameterUpdater());
  if (step_state.device_updater() == nullptr) {
    throw std::logic_error("The training rasterizer created no parameter updater.");
  }
  return step_state;
}

OptimizationRunObservers GaussianSetTrainer::CreateObservers(
    std::stop_token stop_token, std::shared_ptr<ports::ProgressReporter> progress_reporter,
    ports::OptimizationProgressReporter* explicit_iteration_reporter) {
  OptimizationRunObservers observers;
  observers.set_stop_token(stop_token);
  observers.set_iteration_reporter(
      explicit_iteration_reporter != nullptr
          ? explicit_iteration_reporter
          : dynamic_cast<ports::OptimizationProgressReporter*>(progress_reporter.get()));
  observers.set_progress_reporter(std::move(progress_reporter));
  return observers;
}

void GaussianSetTrainer::ApplyMemoryBudget(const domain::splat::GaussianSet& initial_gaussians,
                                           SceneOptimizationResult* result) {
  memory_state_ = InitialMemoryBudgetChecker(views_, *rasterizer_, *view_image_cache_)
                      .Run(initial_gaussians, settings_, result);
  max_gaussian_count_ = settings_.max_gaussian_count() > 0
                            ? settings_.max_gaussian_count()
                            : static_cast<int>(initial_gaussians.size());
  ApplyMemoryCap();
  result->set_effective_max_gaussian_count(max_gaussian_count_);
  result->set_effective_scene_scale(scene_scale_);
}

void GaussianSetTrainer::RunIterations(const OptimizationRunObservers& observers,
                                       SceneOptimizationResult* result) {
  const int total_iterations = settings_.max_iterations();
  const OptimizationIterationReporter iteration_reporter(observers, settings_);
  std::vector<domain::splat::IterationReport>& iteration_reports = result->iteration_reports();
  iteration_reports.reserve(static_cast<std::size_t>(total_iterations));
  preview_state_.set_last_snapshot_time(std::chrono::steady_clock::now());
  const std::stop_token& stop_token = observers.stop_token();
  domain::splat::GaussianSet& gaussians = parameters_.gaussians();
  for (int iteration = 0; iteration < total_iterations; ++iteration) {
    if (stop_token.stop_requested()) {
      result->set_was_cancelled(true);
      result->set_stop(SceneOptimizationStop::kCancelled);
      return;
    }
    IterationOutcome outcome = RunIteration(iteration);
    if (!outcome.report().has_value()) {
      RecordStop(std::move(outcome), result);
      return;
    }
    iteration_reports.push_back(*outcome.report());
    iteration_reporter.Run(iteration, total_iterations, iteration_reports.back(), &step_state_,
                           &gaussians, &preview_state_);
  }
}

void GaussianSetTrainer::RecordStop(IterationOutcome outcome,
                                    SceneOptimizationResult* result) const {
  const SceneOptimizationStageFailure stage_failure = FindStageFailure();
  result->set_stop(outcome.stop());
  result->set_stop_message(outcome.stop_message());
  result->set_failure(stage_failure.failure());
  result->set_failure_view_index(stage_failure.view_index());
  result->set_render_failure(stage_failure.render_failure());
  result->iteration_reports().resize(static_cast<std::size_t>(outcome.kept_iteration_count()));
}

SceneOptimizationStageFailure GaussianSetTrainer::FindStageFailure() const {
  if (gradient_failure_.failure().has_value()) {
    return gradient_failure_;
  }
  return step_state_.failure();
}

void GaussianSetTrainer::CollectResult(SceneOptimizationResult* result) {
  result->set_effective_max_gaussian_count(max_gaussian_count_);
  CollectMemoryAdvice(&memory_state_, result);
  if (result->stop() == SceneOptimizationStop::kAborted) {
    return;
  }
  if (result->stop() == SceneOptimizationStop::kCompleted ||
      result->stop() == SceneOptimizationStop::kCancelled) {
    GaussianMirrorSynchronizer::Run(&step_state_, &parameters_.gaussians());
  }
  MoveFiniteGaussians(&parameters_, result);
  result->cameras() = std::move(parameters_.cameras());
}

void GaussianSetTrainer::CollectMemoryAdvice(OptimizationMemoryState* memory_state,
                                             SceneOptimizationResult* result) {
  if (result->suggested_max_gaussian_count() == 0) {
    result->set_suggested_max_gaussian_count(memory_state->growth_suggested_count());
  }
  std::vector<std::string> growth_warnings = std::move(memory_state->growth_warnings());
  for (std::string& warning : growth_warnings) {
    result->warnings().push_back(std::move(warning));
  }
}

void GaussianSetTrainer::MoveFiniteGaussians(GaussianTrainingParameters* parameters,
                                             SceneOptimizationResult* result) {
  const std::vector<Eigen::Index> finite_rows = CalculateFiniteRows(parameters->gaussians());
  result->set_dropped_non_finite_count(static_cast<int>(
      parameters->gaussians().size() - static_cast<Eigen::Index>(finite_rows.size())));
  result->gaussians() =
      result->dropped_non_finite_count() == 0
          ? std::move(parameters->gaussians())
          : geometry::GaussianSetRowSelector::Select(parameters->gaussians(), finite_rows);
}

std::vector<Eigen::Index> GaussianSetTrainer::CalculateFiniteRows(
    const domain::splat::GaussianSet& gaussians) {
  std::vector<Eigen::Index> finite_rows;
  finite_rows.reserve(static_cast<std::size_t>(gaussians.size()));
  for (Eigen::Index row = 0; row < gaussians.size(); ++row) {
    if (IsFiniteRow(gaussians, row)) {
      finite_rows.push_back(row);
    }
  }
  return finite_rows;
}

bool GaussianSetTrainer::IsFiniteRow(const domain::splat::GaussianSet& gaussians,
                                     Eigen::Index row) {
  return gaussians.positions().row(row).allFinite() &&
         gaussians.log_scales().row(row).allFinite() &&
         gaussians.rotations().row(row).allFinite() &&
         std::isfinite(gaussians.logit_opacities()(row)) &&
         gaussians.sh_coefficients().row(row).allFinite();
}

IterationOutcome GaussianSetTrainer::RunIteration(int iteration) {
  std::optional<IterationGradients> iteration_gradients;
  try {
    iteration_gradients = CalculateIterationGradients(iteration);
  } catch (const ports::SplatRasterizerResourceExhaustedError& error) {
    return EndRun(SceneOptimizationStop::kResourceExhausted, error.what(), error.what(), iteration);
  } catch (const std::bad_alloc& error) {
    return EndRun(SceneOptimizationStop::kResourceExhausted, kOutOfHostMemoryMessage_, error.what(),
                  iteration);
  }
  if (!iteration_gradients.has_value()) {
    return Abort(std::string());
  }
  std::optional<domain::splat::IterationReport> report =
      UpdateIteration(iteration, *iteration_gradients);
  if (!report.has_value()) {
    return Abort(std::string());
  }
  return Complete(std::move(*report));
}

IterationOutcome GaussianSetTrainer::EndRun(SceneOptimizationStop stop, const std::string& message,
                                            const std::string& unrecovered_message, int iteration) {
  IterationStop iteration_stop;
  iteration_stop.set_stop(stop);
  iteration_stop.set_message(message);
  iteration_stop.set_unrecovered_message(unrecovered_message);
  iteration_stop.set_iteration(iteration);
  return OptimizationIterationRecoverer::Run(iteration_stop, &step_state_, &parameters_);
}

IterationOutcome GaussianSetTrainer::Complete(domain::splat::IterationReport report) {
  IterationOutcome outcome;
  outcome.report() = std::move(report);
  return outcome;
}

IterationOutcome GaussianSetTrainer::Abort(const std::string& message) {
  IterationOutcome outcome;
  outcome.set_stop(SceneOptimizationStop::kAborted);
  outcome.set_stop_message(message);
  return outcome;
}

std::optional<IterationGradients> GaussianSetTrainer::CalculateIterationGradients(int iteration) {
  LoadDeviceParameters();
  const geometry::ViewVisit visit = view_scheduler_.Run(iteration);
  return gradient_calculator_.Run(
      iteration, visit, parameters_.gaussians(),
      parameters_.cameras()[static_cast<std::size_t>(visit.view_index())]);
}

void GaussianSetTrainer::LoadDeviceParameters() {
  if (!DeviceParameterLoader::Run(parameters_, &step_state_)) {
    return;
  }
  ResidentParameterBinder::Run(*rasterizer_, &step_state_);
  step_state_.device_updater()->UpdateSmoothingFilter(parameters_.cameras());
}

std::optional<domain::splat::IterationReport> GaussianSetTrainer::UpdateIteration(
    int iteration, const IterationGradients& iteration_gradients) {
  const domain::splat::OptimizationLearningRates learning_rates =
      CalculateLearningRates(settings_.max_iterations(), scene_scale_, iteration);
  if (!StepParameters(iteration, iteration_gradients, learning_rates)) {
    return std::nullopt;
  }
  domain::splat::IterationReport report;
  const geometry::StructureDensificationEvents events =
      geometry::StructureDensificationScheduleCalculator::Run(settings_, iteration);
  ControlDensity(iteration, events, &report);
  if (events.updates_smoothing_filter()) {
    step_state_.device_updater()->UpdateSmoothingFilter(parameters_.cameras());
    step_state_.set_is_mirror_stale(true);
  }
  FillIterationReport(iteration, iteration_gradients, &report);
  return report;
}

domain::splat::OptimizationLearningRates GaussianSetTrainer::CalculateLearningRates(
    int max_iterations, float scene_scale, int iteration) {
  const std::optional<float> decayed_learning_rate =
      geometry::LearningRateCalculatorWithExponentialDecay::Run(
          kPositionLearningRate_, kFinalPositionLearningRate_, iteration, max_iterations);
  if (!decayed_learning_rate.has_value()) {
    throw std::invalid_argument("A learning-rate schedule needs at least one iteration.");
  }
  domain::splat::OptimizationLearningRates learning_rates;
  learning_rates.set_position(scene_scale * *decayed_learning_rate);
  learning_rates.set_log_scale(kLogScaleLearningRate_);
  learning_rates.set_rotation(kRotationLearningRate_);
  learning_rates.set_logit_opacity(kLogitOpacityLearningRate_);
  learning_rates.set_sh_dc(kShDcLearningRate_);
  learning_rates.set_sh_rest(kShRestLearningRate_);
  return learning_rates;
}

bool GaussianSetTrainer::StepParameters(
    int iteration, const IterationGradients& iteration_gradients,
    const domain::splat::OptimizationLearningRates& learning_rates) {
  GaussianParameterStepper::Run(settings_, iteration, iteration_gradients, learning_rates,
                                &step_state_, &parameters_);
  return CameraPoseStepper::Run(settings_, iteration_gradients, &parameters_,
                                &step_state_.failure());
}

void GaussianSetTrainer::ControlDensity(int iteration,
                                        const geometry::StructureDensificationEvents& events,
                                        domain::splat::IterationReport* report) {
  ports::GaussianParameterUpdater& updater = *step_state_.device_updater();
  if (events.resets_opacity()) {
    updater.ResetOpacity(kOpacityResetDecay_);
    step_state_.set_is_mirror_stale(true);
  }
  if (events.prunes_by_removal_cost()) {
    const ports::StructureDensifyOutcome outcome = updater.PruneByRemovalCost(kKeepFraction_);
    ResizeMirror(outcome.gaussian_count());
    report->set_pruned_count(outcome.pruned_count());
  }
  if (!events.densifies()) {
    return;
  }
  CheckGrowthMemory(iteration);
  ports::StructureDensifyRequest request;
  request.set_is_structure_tick(events.is_structure_tick());
  request.set_max_gaussian_count(max_gaussian_count_);
  request.set_gradient_threshold(kGradientThreshold_);
  request.set_structure_gradient_threshold(kStructureGradientThreshold_);
  request.set_split_ratio(kSplitRatio_);
  request.set_prune_ratio(kPruneRatio_);
  request.set_split_power(kSplitPower_);
  request.set_max_split_factor(kMaxSplitFactor_);
  request.set_child_scale_power(kChildScalePower_);
  request.set_min_opacity(events.is_structure_tick()
                              ? IterationGradientEvaluator::kStructureMinOpacity_
                              : kMinOpacity_);
  request.set_opacity_cap(kOpacityCap_);
  request.set_dense_scale(kDenseScale_ * scene_scale_);
  request.set_big_scale(events.prunes_big_splats() ? kBigScale_ * scene_scale_ : 0.0f);
  request.set_seed(static_cast<std::uint32_t>(random_engine_()));
  const ports::StructureDensifyOutcome outcome = updater.DensifyWithStructure(request);
  ResizeMirror(outcome.gaussian_count());
  report->set_added_count(outcome.added_count());
  report->set_pruned_count(outcome.pruned_count());
}

void GaussianSetTrainer::ResizeMirror(int gaussian_count) {
  domain::splat::GaussianSet& gaussians = parameters_.gaussians();
  const Eigen::Index count = gaussian_count;
  gaussians.positions().resize(count, 3);
  gaussians.log_scales().resize(count, 3);
  gaussians.rotations().resize(count, domain::splat::GaussianSet::kRotationColumnCount_);
  gaussians.logit_opacities().resize(count);
  gaussians.sh_coefficients().resize(count, gaussians.sh_coefficients().cols());
  step_state_.set_is_mirror_stale(true);
}

void GaussianSetTrainer::CheckGrowthMemory(int iteration) {
  growth_memory_checker_.Run(iteration, parameters_.gaussians(), max_gaussian_count_,
                             &memory_state_);
  ApplyMemoryCap();
}

void GaussianSetTrainer::ApplyMemoryCap() {
  const std::size_t cap = memory_state_.memory_cap_count();
  if (cap > 0 && cap < static_cast<std::size_t>(max_gaussian_count_)) {
    max_gaussian_count_ = static_cast<int>(cap);
  }
}

void GaussianSetTrainer::FillIterationReport(int iteration,
                                             const IterationGradients& iteration_gradients,
                                             domain::splat::IterationReport* report) const {
  const domain::frame::PhotometricLoss& loss = iteration_gradients.loss();
  report->set_iteration(iteration);
  report->set_view_index(iteration_gradients.view_index());
  report->set_l1_loss(loss.l1_value());
  report->set_dssim_loss(loss.dssim_value());
  report->set_photometric_loss(loss.value());
  report->set_peak_signal_to_noise_ratio(iteration_gradients.peak_signal_to_noise_ratio());
  report->set_gaussian_count(static_cast<int>(parameters_.gaussians().size()));
}

}  // namespace phase::core::module
