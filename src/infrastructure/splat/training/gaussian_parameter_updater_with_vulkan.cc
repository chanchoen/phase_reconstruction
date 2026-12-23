#include "infrastructure/splat/training/gaussian_parameter_updater_with_vulkan.h"

#include <span>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "core/geometry/filtering/removal_cost_threshold_calculator.h"
#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "core/geometry/splatting/smoothing_filter_bake_calculator.h"
#include "infrastructure/splat/training/splat_densify_kernels.h"
#include "infrastructure/splat/training/splat_gaussian_column_transfer_with_vulkan.h"
#include "infrastructure/splat/training/splat_optimization_kernels.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"

namespace phase::infrastructure::splat {
struct GaussianParameterUpdaterWithVulkan::Resources {
  enum Slot : std::size_t {
    kParameters,
    kMoments,
    kDensify,
    kParametersAlternate,
    kMomentsAlternate,
    kDensifyAlternate,
    kGradients,
    kLearningRates,
    kReadback,
    kPlans,
    kRowCounts,
    kOffsets,
    kBlocks,
    kCounters,
    kCameras,
    kSlotCount
  };

  static std::vector<vulkan::VulkanBufferPoolSlot> Slots() {
    const VkBufferUsageFlags resident = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                        VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                                        VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    std::vector<vulkan::VulkanBufferPoolSlot> slots(
        kSlotCount, {resident, vulkan::VulkanMemoryKind::kDeviceLocal,
                     vulkan::VulkanMemoryPriority::kResident});
    slots[kLearningRates] = {storage, vulkan::VulkanMemoryKind::kHostUpload};
    slots[kReadback] = {VK_BUFFER_USAGE_TRANSFER_DST_BIT, vulkan::VulkanMemoryKind::kHostReadback};
    slots[kPlans] = {resident, vulkan::VulkanMemoryKind::kDeviceLocal};
    slots[kRowCounts] = {resident, vulkan::VulkanMemoryKind::kDeviceLocal};
    slots[kOffsets] = {resident, vulkan::VulkanMemoryKind::kDeviceLocal};
    slots[kBlocks] = {resident, vulkan::VulkanMemoryKind::kHostReadback};
    slots[kCounters] = {resident, vulkan::VulkanMemoryKind::kHostReadback};
    slots[kCameras] = {storage, vulkan::VulkanMemoryKind::kHostUpload};
    return slots;
  }

  explicit Resources(vulkan::VulkanDevice& device)
      : adam(device, {"gaussian_adam_step",
                      SplatOptimizationKernels::AdamStep(),
                      {0, 1, 3, 5},
                      sizeof(VulkanGaussianAdamConstants),
                      {}}),
        decide(device, {"densify_decide",
                        SplatDensifyKernels::Decide(),
                        {0, 1, 2, 3, 4},
                        sizeof(VulkanDensifyDecideConstants),
                        {}}),
        scan(device, {"densify_scan",
                      SplatDensifyKernels::Scan(),
                      {0, 1, 2},
                      sizeof(VulkanDensifyScanConstants),
                      {}}),
        write(device, {"densify_write",
                       SplatDensifyKernels::Write(),
                       {0, 1, 2, 3, 4, 5, 6, 7},
                       sizeof(VulkanDensifyWriteConstants),
                       {}}),
        opacity_reset(device, {"densify_opacity_reset",
                               SplatDensifyKernels::OpacityReset(),
                               {0, 1},
                               sizeof(VulkanOpacityResetConstants),
                               {}}),
        smoothing(device, {"calculate_smoothing_variances",
                           SplatDensifyKernels::SmoothingVariances(),
                           {0, 1, 2},
                           sizeof(VulkanSmoothingVarianceConstants),
                           {}}),
        buffers(device.allocator(), Slots(), "Gaussian parameter update",
                [&device](vulkan::VulkanBuffer&& buffer) { device.Retire(std::move(buffer)); }),
        frames(device.queue(), 1),
        uploads(device.allocator(), vulkan::VulkanMemoryKind::kHostUpload) {}

  vulkan::VulkanComputeKernel adam;
  vulkan::VulkanComputeKernel decide;
  vulkan::VulkanComputeKernel scan;
  vulkan::VulkanComputeKernel write;
  vulkan::VulkanComputeKernel opacity_reset;
  vulkan::VulkanComputeKernel smoothing;
  vulkan::VulkanBufferPool buffers;
  vulkan::VulkanFrameRing frames;
  vulkan::VulkanStagingRing uploads;
  VulkanResidentGaussians resident;
};

GaussianParameterUpdaterWithVulkan::GaussianParameterUpdaterWithVulkan(
    std::shared_ptr<vulkan::VulkanDevice> device)
    : device_(std::move(device)) {
  if (device_ == nullptr) {
    throw std::invalid_argument("The Vulkan parameter update needs a Vulkan device.");
  }
  const VkPhysicalDeviceLimits& limits = device_->handles().limits();
  if (limits.maxComputeWorkGroupInvocations < SplatOptimizationKernels::kAdamWorkgroupSize_ ||
      limits.maxComputeWorkGroupSize[0] < SplatOptimizationKernels::kAdamWorkgroupSize_) {
    throw std::runtime_error("The Vulkan Adam step needs 256-invocation workgroups.");
  }
  resources_ = std::make_unique<Resources>(*device_);
}

GaussianParameterUpdaterWithVulkan::~GaussianParameterUpdaterWithVulkan() {
  try {
    resources_->frames.WaitAll();
  } catch (...) {}
}

void GaussianParameterUpdaterWithVulkan::Load(const domain::splat::GaussianSet& gaussians,
                                              const domain::splat::AdamOptimizerState& state) {
  if (!gaussians.IsValid() || gaussians.size() == 0) {
    throw std::invalid_argument("The resident Gaussian set must be valid and non-empty.");
  }
  const Eigen::Index count = gaussians.size();
  const Eigen::Index sh_columns = gaussians.sh_coefficients().cols();
  if (state.IsStarted()) {
    for (const auto* moments : {&state.first_moments(), &state.second_moments()}) {
      const bool matches =
          moments->positions().rows() == count && moments->log_scales().rows() == count &&
          moments->rotations().rows() == count && moments->logit_opacities().size() == count &&
          moments->sh_coefficients().rows() == count &&
          moments->sh_coefficients().cols() == sh_columns;
      if (!matches) {
        throw std::invalid_argument("Optimizer state does not match the Gaussian set.");
      }
    }
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  is_loaded_ = false;
  is_alternate_ = false;
  Resources& resources = *resources_;
  const std::size_t rows = static_cast<std::size_t>(count);
  const std::size_t columns =
      VulkanResidentGaussians::kGeometryColumns_ + static_cast<std::size_t>(sh_columns);
  const std::size_t bytes = columns * rows * sizeof(float);
  if (columns * rows > std::numeric_limits<std::uint32_t>::max() ||
      rows > static_cast<std::size_t>(device_->handles().limits().maxComputeWorkGroupCount[0]) *
                 SplatOptimizationKernels::kAdamWorkgroupSize_) {
    throw std::invalid_argument("The Gaussian set is too large for the Vulkan parameter update.");
  }
  vulkan::VulkanBufferPool& buffers = resources.buffers;
  vulkan::VulkanBuffer& parameters = buffers.Acquire(CurrentSlot(Resources::kParameters), bytes);
  vulkan::VulkanBuffer& moments = buffers.Acquire(CurrentSlot(Resources::kMoments), bytes);
  vulkan::VulkanBuffer& gradient_buffer = buffers.Acquire(
      Resources::kGradients, VulkanResidentGaussians::CalculateGradientByteCount(columns, rows));
  const std::size_t densify_bytes = SplatDensifyKernels::kDensifyColumns_ * rows * sizeof(float);
  vulkan::VulkanBuffer& densify = buffers.Acquire(CurrentSlot(Resources::kDensify), densify_bytes);

  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  recording.Fill(densify, 0, densify_bytes);
  SplatGaussianColumnTransferWithVulkan::Upload(
      recording, parameters, rows, gaussians.positions(), gaussians.log_scales(),
      gaussians.rotations(), gaussians.logit_opacities(), gaussians.sh_coefficients());
  std::vector<std::uint32_t> packed_moments;
  if (state.IsStarted()) {
    packed_moments = PackMoments(state, rows, columns);
    recording.Upload(moments, packed_moments.data(), packed_moments.size() * sizeof(std::uint32_t));
  }
  recording.SubmitAndWait();

  count_ = count;
  sh_column_count_ = sh_columns;
  sh_degree_ = gaussians.sh_degree();
  resources.resident.set_parameters(&parameters);
  resources.resident.set_gradients(&gradient_buffer);
  resources.resident.set_densify(&densify);
  resources.resident.set_count(static_cast<int>(count));
  resources.resident.set_sh_degree(gaussians.sh_degree());
  resources.resident.set_sh_column_count(static_cast<int>(sh_columns));
  is_started_ = state.IsStarted();
  step_count_ = state.IsStarted() ? state.step_count() : 0;
  limited_sh_degree_.reset();
  is_loaded_ = true;
}

void GaussianParameterUpdaterWithVulkan::LimitShDegree(int sh_degree) {
  if (sh_degree < 0) {
    throw std::invalid_argument("The SH degree limit must not be negative.");
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  limited_sh_degree_ = sh_degree;
}

void GaussianParameterUpdaterWithVulkan::Step(
    const domain::splat::GaussianSetGradients& gradients,
    const domain::splat::OptimizationLearningRates& learning_rates) {
  const std::lock_guard<std::mutex> lock(mutex_);
  RequireLoaded("Step");
  if (!AreGradientsResident(gradients)) {
    throw std::invalid_argument(
        "The Vulkan parameter update reads the gradients the bound rasterizer left on the device.");
  }
  Resources& resources = *resources_;
  const std::size_t rows = static_cast<std::size_t>(count_);
  const std::size_t columns = ColumnCount();
  const std::size_t bytes = columns * rows * sizeof(float);
  const std::size_t group_count = (rows + SplatOptimizationKernels::kAdamWorkgroupSize_ - 1) /
                                  SplatOptimizationKernels::kAdamWorkgroupSize_;
  vulkan::VulkanBufferPool& buffers = resources.buffers;
  vulkan::VulkanBuffer& parameters = buffers.Acquire(CurrentSlot(Resources::kParameters), bytes);
  vulkan::VulkanBuffer& moments = buffers.Acquire(CurrentSlot(Resources::kMoments), bytes);
  vulkan::VulkanBuffer& gradient_buffer = buffers.Acquire(
      Resources::kGradients, VulkanResidentGaussians::CalculateGradientByteCount(columns, rows));
  vulkan::VulkanBuffer& rates = buffers.Acquire(Resources::kLearningRates, columns * sizeof(float));

  step_count_ += 1;
  const double step = static_cast<double>(step_count_);
  VulkanGaussianAdamConstants constants;
  constants.count = static_cast<std::uint32_t>(rows);
  constants.column_count = static_cast<std::uint32_t>(ActiveColumnCount());
  constexpr float kBeta1 = domain::splat::AdamHyperparameters::kBeta1_;
  constexpr float kBeta2 = domain::splat::AdamHyperparameters::kBeta2_;
  constants.beta1 = kBeta1;
  constants.beta2 = kBeta2;
  constants.one_minus_beta1 = 1.0f - kBeta1;
  constants.one_minus_beta2 = 1.0f - kBeta2;
  constants.first_bias_correction =
      static_cast<float>(1.0 - std::pow(static_cast<double>(kBeta1), step));
  constants.second_bias_correction =
      static_cast<float>(1.0 - std::pow(static_cast<double>(kBeta2), step));
  constants.epsilon = domain::splat::AdamHyperparameters::kEpsilon_;
  constants.step = static_cast<std::uint32_t>(step_count_);
  constants.sh_degree_plus_one = static_cast<std::uint32_t>(ActiveShDegree() + 1);

  std::vector<float> column_rates(columns, learning_rates.sh_rest());
  for (std::size_t column = 0; column < 3; ++column) {
    column_rates[VulkanResidentGaussians::kPositionColumn_ + column] = learning_rates.position();
    column_rates[VulkanResidentGaussians::kLogScaleColumn_ + column] = learning_rates.log_scale();
    column_rates[VulkanResidentGaussians::kGeometryColumns_ + column] = learning_rates.sh_dc();
  }
  for (std::size_t column = VulkanResidentGaussians::kRotationColumn_;
       column < VulkanResidentGaussians::kLogitOpacityColumn_; ++column) {
    column_rates[column] = learning_rates.rotation();
  }
  column_rates[VulkanResidentGaussians::kLogitOpacityColumn_] = learning_rates.logit_opacity();

  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  if (!is_started_) {
    recording.Fill(moments, 0, bytes);
    is_started_ = true;
  }
  recording.Upload(rates, column_rates.data(), columns * sizeof(float));
  using Access = vulkan::VulkanResourceAccess;
  recording.Dispatch(resources.adam,
                     {{&parameters, Access::kComputeReadWrite},
                      {&moments, Access::kComputeReadWrite},
                      {&gradient_buffer, Access::kComputeRead},
                      {&rates, Access::kComputeRead}},
                     &constants, sizeof(constants), static_cast<std::uint32_t>(group_count));
  recording.Submit();
}

std::size_t GaussianParameterUpdaterWithVulkan::CurrentSlot(std::size_t slot) const {
  if (!is_alternate_) {
    return slot;
  }
  switch (slot) {
    case Resources::kParameters:
      return Resources::kParametersAlternate;
    case Resources::kMoments:
      return Resources::kMomentsAlternate;
    case Resources::kDensify:
      return Resources::kDensifyAlternate;
    default:
      return slot;
  }
}

std::size_t GaussianParameterUpdaterWithVulkan::NextSlot(std::size_t slot) const {
  is_alternate_ = !is_alternate_;
  const std::size_t next = CurrentSlot(slot);
  is_alternate_ = !is_alternate_;
  return next;
}

void GaussianParameterUpdaterWithVulkan::ResetOpacity(float decay) {
  if (!(decay > 0.0f && decay <= 1.0f)) {
    throw std::invalid_argument("The opacity reset decay must lie in (0, 1].");
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  RequireLoaded("ResetOpacity");
  Resources& resources = *resources_;
  const std::size_t rows = static_cast<std::size_t>(count_);
  const std::size_t bytes = ColumnCount() * rows * sizeof(float);
  vulkan::VulkanBuffer& parameters =
      resources.buffers.Acquire(CurrentSlot(Resources::kParameters), bytes);
  vulkan::VulkanBuffer& moments =
      resources.buffers.Acquire(CurrentSlot(Resources::kMoments), bytes);
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  if (!is_started_) {
    recording.Fill(moments, 0, bytes);
    is_started_ = true;
  }
  const VulkanOpacityResetConstants constants{static_cast<std::uint32_t>(rows), decay};
  using Access = vulkan::VulkanResourceAccess;
  recording.Dispatch(
      resources.opacity_reset,
      {{&parameters, Access::kComputeReadWrite}, {&moments, Access::kComputeReadWrite}}, &constants,
      sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(rows, SplatDensifyKernels::kLineWorkgroupSize_));
  recording.SubmitAndWait();
}

void GaussianParameterUpdaterWithVulkan::UpdateSmoothingFilter(
    const std::vector<domain::frame::PinholeCamera>& cameras) {
  if (cameras.empty()) {
    throw std::invalid_argument("The smoothing filter needs at least one camera.");
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  RequireLoaded("UpdateSmoothingFilter");
  Resources& resources = *resources_;
  const std::size_t rows = static_cast<std::size_t>(count_);
  const std::size_t bytes = ColumnCount() * rows * sizeof(float);
  const std::size_t densify_bytes = SplatDensifyKernels::kDensifyColumns_ * rows * sizeof(float);
  const std::vector<float> camera_values = PackSmoothingCameras(cameras);
  const std::size_t camera_bytes = camera_values.size() * sizeof(float);
  vulkan::VulkanBuffer& parameters =
      resources.buffers.Acquire(CurrentSlot(Resources::kParameters), bytes);
  vulkan::VulkanBuffer& densify =
      resources.buffers.Acquire(CurrentSlot(Resources::kDensify), densify_bytes);
  vulkan::VulkanBuffer& camera_buffer =
      resources.buffers.Acquire(Resources::kCameras, camera_bytes);
  VulkanSmoothingVarianceConstants constants;
  constants.count = static_cast<std::uint32_t>(rows);
  constants.camera_count = static_cast<std::uint32_t>(cameras.size());
  constants.variance_scale = kSmoothingVarianceScale_;
  constants.screen_margin = kSmoothingScreenMargin_;
  constants.near_depth = core::geometry::EwaProjectionOptions{}.near_depth();
  using Access = vulkan::VulkanResourceAccess;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  recording.Upload(camera_buffer, camera_values.data(), camera_bytes);
  recording.Dispatch(
      resources.smoothing,
      {{&parameters, Access::kComputeRead},
       {&camera_buffer, Access::kComputeRead},
       {&densify, Access::kComputeReadWrite}},
      &constants, sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(rows, SplatDensifyKernels::kLineWorkgroupSize_));
  recording.Submit();
}

std::vector<float> GaussianParameterUpdaterWithVulkan::PackSmoothingCameras(
    const std::vector<domain::frame::PinholeCamera>& cameras) {
  std::vector<float> values;
  values.reserve(cameras.size() * SplatDensifyKernels::kSmoothingCameraFloats_);
  for (const domain::frame::PinholeCamera& camera : cameras) {
    const Eigen::Matrix3f& rotation = camera.rotation_camera_from_world();
    const Eigen::Vector3f& translation = camera.translation_camera_from_world();
    for (int row = 0; row < 3; ++row) {
      for (int column = 0; column < 3; ++column) {
        values.push_back(rotation(row, column));
      }
    }
    for (int row = 0; row < 3; ++row) {
      values.push_back(translation(row));
    }
    values.insert(values.end(),
                  {camera.fx(), camera.fy(), camera.cx(), camera.cy(),
                   static_cast<float>(camera.width()), static_cast<float>(camera.height())});
  }
  return values;
}

core::ports::StructureDensifyOutcome GaussianParameterUpdaterWithVulkan::DensifyWithStructure(
    const core::ports::StructureDensifyRequest& request) {
  const std::lock_guard<std::mutex> lock(mutex_);
  RequireLoaded("DensifyWithStructure");
  Resources& resources = *resources_;
  vulkan::VulkanBufferPool& buffers = resources.buffers;
  const std::size_t rows = static_cast<std::size_t>(count_);
  const std::size_t columns = ColumnCount();
  const std::size_t bytes = columns * rows * sizeof(float);
  const std::size_t densify_bytes = SplatDensifyKernels::kDensifyColumns_ * rows * sizeof(float);
  vulkan::VulkanBuffer& parameters = buffers.Acquire(CurrentSlot(Resources::kParameters), bytes);
  vulkan::VulkanBuffer& densify = buffers.Acquire(CurrentSlot(Resources::kDensify), densify_bytes);
  vulkan::VulkanBuffer& plans = buffers.Acquire(Resources::kPlans, rows * sizeof(std::uint32_t));
  vulkan::VulkanBuffer& row_counts =
      buffers.Acquire(Resources::kRowCounts, rows * sizeof(std::uint32_t));
  vulkan::VulkanBuffer& counters =
      buffers.Acquire(Resources::kCounters, kDensifyCounterCount_ * sizeof(std::uint32_t));
  StartMoments();

  VulkanDensifyDecideConstants decide{};
  decide.count = static_cast<std::uint32_t>(rows);
  decide.is_structure_tick = request.is_structure_tick() ? 1u : 0u;
  decide.gradient_threshold = request.gradient_threshold();
  decide.structure_gradient_threshold = request.structure_gradient_threshold();
  decide.split_ratio = request.split_ratio();
  decide.prune_ratio = request.prune_ratio();
  decide.split_power = request.split_power();
  decide.max_split_factor =
      static_cast<std::uint32_t>(std::clamp(request.max_split_factor(), 1, kMaxSplitFactor_));
  decide.min_opacity = request.min_opacity();
  decide.dense_scale = request.dense_scale();
  decide.big_scale = request.big_scale();
  decide.accept_probability = 1.0f;
  decide.seed = request.seed();
  std::array<std::uint32_t, kDensifyCounterCount_> counts =
      Decide(decide, parameters, densify, plans, row_counts, counters);
  const std::size_t pruned = counts[0];
  const std::size_t requested = counts[1];
  const std::size_t capacity = request.max_gaussian_count() > 0
                                   ? static_cast<std::size_t>(request.max_gaussian_count())
                                   : rows;
  const std::size_t base = rows - pruned;
  const double room = capacity > base ? static_cast<double>(capacity - base) : 0.0;
  for (int attempt = 0;
       attempt < kCapacityAttempts_ && counts[1] > 0 && base + counts[1] > capacity; ++attempt) {
    const double accepted =
        static_cast<double>(counts[1]) /
        static_cast<double>(std::max(decide.accept_probability, kMinAcceptProbability_));
    decide.accept_probability = static_cast<float>(
        std::clamp(room / accepted * (attempt == 0 ? 1.0 : kRetryAcceptScale_), 0.0, 1.0));
    counts = Decide(decide, parameters, densify, plans, row_counts, counters);
  }
  if (base + counts[1] > capacity) {
    decide.accept_probability = 0.0f;
    counts = Decide(decide, parameters, densify, plans, row_counts, counters);
  }
  const std::size_t next_rows = rows - counts[0] + counts[1];
  core::ports::StructureDensifyOutcome outcome;
  outcome.set_pruned_count(static_cast<int>(counts[0]));
  outcome.set_added_count(static_cast<int>(counts[1]));
  outcome.set_grown_count(static_cast<int>(counts[2]));
  outcome.set_requested_added_count(static_cast<int>(requested));
  if (next_rows == 0) {
    throw std::runtime_error("Densification would remove every Gaussian.");
  }

  VulkanDensifyWriteConstants write{};
  write.is_structure_tick = decide.is_structure_tick;
  write.scale_power = request.child_scale_power();
  write.split_shrink = kSplitShrink_;
  const float cap = std::clamp(request.opacity_cap(), kOpacityEpsilon_, 1.0f - kOpacityEpsilon_);
  write.opacity_cap_logit = request.opacity_cap() >= 1.0f ? std::numeric_limits<float>::max()
                                                          : std::log(cap / (1.0f - cap));
  write.seed = request.seed() * 2654435761u + 0x9e3779b9u;
  WriteDecidedRows(next_rows, write);
  outcome.set_gaussian_count(static_cast<int>(next_rows));
  return outcome;
}

core::ports::StructureDensifyOutcome GaussianParameterUpdaterWithVulkan::PruneByRemovalCost(
    float keep_fraction) {
  const std::lock_guard<std::mutex> lock(mutex_);
  RequireLoaded("PruneByRemovalCost");
  Resources& resources = *resources_;
  vulkan::VulkanBufferPool& buffers = resources.buffers;
  const std::size_t rows = static_cast<std::size_t>(count_);
  const std::size_t bytes = ColumnCount() * rows * sizeof(float);
  const std::size_t densify_bytes = SplatDensifyKernels::kDensifyColumns_ * rows * sizeof(float);
  vulkan::VulkanBuffer& parameters = buffers.Acquire(CurrentSlot(Resources::kParameters), bytes);
  vulkan::VulkanBuffer& densify = buffers.Acquire(CurrentSlot(Resources::kDensify), densify_bytes);
  vulkan::VulkanBuffer& plans = buffers.Acquire(Resources::kPlans, rows * sizeof(std::uint32_t));
  vulkan::VulkanBuffer& row_counts =
      buffers.Acquire(Resources::kRowCounts, rows * sizeof(std::uint32_t));
  vulkan::VulkanBuffer& counters =
      buffers.Acquire(Resources::kCounters, kDensifyCounterCount_ * sizeof(std::uint32_t));
  StartMoments();

  const std::vector<float> statistics = ReadColumns(densify, SplatDensifyKernels::kDensifyColumns_);
  const std::span<const float> columns(statistics);
  const core::geometry::RemovalCostThreshold threshold =
      core::geometry::RemovalCostThresholdCalculator::Run(
          columns.subspan(SplatDensifyKernels::kRemovalCostColumn_ * rows, rows),
          columns.subspan(SplatDensifyKernels::kRemovalViewColumn_ * rows, rows), keep_fraction);
  VulkanDensifyDecideConstants decide{};
  decide.count = static_cast<std::uint32_t>(rows);
  decide.accept_probability = 1.0f;
  decide.prunes_by_removal_cost = 1u;
  decide.removal_cost_threshold = threshold.threshold();
  const std::array<std::uint32_t, kDensifyCounterCount_> counts =
      Decide(decide, parameters, densify, plans, row_counts, counters);
  const std::size_t next_rows = rows - counts[0];
  if (next_rows == 0) {
    throw std::runtime_error("Pruning by removal cost would remove every Gaussian.");
  }
  VulkanDensifyWriteConstants write{};
  write.opacity_cap_logit = std::numeric_limits<float>::max();
  WriteDecidedRows(next_rows, write);
  core::ports::StructureDensifyOutcome outcome;
  outcome.set_gaussian_count(static_cast<int>(next_rows));
  outcome.set_pruned_count(static_cast<int>(counts[0]));
  return outcome;
}

void GaussianParameterUpdaterWithVulkan::StartMoments() {
  if (is_started_) {
    return;
  }
  Resources& resources = *resources_;
  const std::size_t bytes = ColumnCount() * static_cast<std::size_t>(count_) * sizeof(float);
  vulkan::VulkanBuffer& moments =
      resources.buffers.Acquire(CurrentSlot(Resources::kMoments), bytes);
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  recording.Fill(moments, 0, bytes);
  recording.SubmitAndWait();
  is_started_ = true;
}

void GaussianParameterUpdaterWithVulkan::WriteDecidedRows(std::size_t next_rows,
                                                          VulkanDensifyWriteConstants write) {
  Resources& resources = *resources_;
  vulkan::VulkanBufferPool& buffers = resources.buffers;
  const std::size_t rows = static_cast<std::size_t>(count_);
  const std::size_t columns = ColumnCount();
  const std::size_t bytes = columns * rows * sizeof(float);
  const std::size_t densify_bytes = SplatDensifyKernels::kDensifyColumns_ * rows * sizeof(float);
  vulkan::VulkanBuffer& parameters = buffers.Acquire(CurrentSlot(Resources::kParameters), bytes);
  vulkan::VulkanBuffer& moments = buffers.Acquire(CurrentSlot(Resources::kMoments), bytes);
  vulkan::VulkanBuffer& densify = buffers.Acquire(CurrentSlot(Resources::kDensify), densify_bytes);
  vulkan::VulkanBuffer& plans = buffers.Acquire(Resources::kPlans, rows * sizeof(std::uint32_t));
  vulkan::VulkanBuffer& row_counts =
      buffers.Acquire(Resources::kRowCounts, rows * sizeof(std::uint32_t));
  vulkan::VulkanBuffer& offsets =
      buffers.Acquire(Resources::kOffsets, rows * sizeof(std::uint32_t));
  const std::size_t block_count =
      (rows + SplatDensifyKernels::kScanBlockSize_ - 1) / SplatDensifyKernels::kScanBlockSize_;
  vulkan::VulkanBuffer& blocks =
      buffers.Acquire(Resources::kBlocks, (block_count + 1) * sizeof(std::uint32_t));
  const std::size_t next_bytes = columns * next_rows * sizeof(float);
  const std::size_t next_densify_bytes =
      SplatDensifyKernels::kDensifyColumns_ * next_rows * sizeof(float);
  vulkan::VulkanBuffer& next_parameters =
      buffers.Acquire(NextSlot(Resources::kParameters), next_bytes);
  vulkan::VulkanBuffer& next_moments = buffers.Acquire(NextSlot(Resources::kMoments), next_bytes);
  vulkan::VulkanBuffer& next_densify =
      buffers.Acquire(NextSlot(Resources::kDensify), next_densify_bytes);
  vulkan::VulkanBuffer& gradient_buffer =
      buffers.Acquire(Resources::kGradients,
                      VulkanResidentGaussians::CalculateGradientByteCount(columns, next_rows));

  using Access = vulkan::VulkanResourceAccess;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  const std::uint32_t row_groups = static_cast<std::uint32_t>(block_count);
  for (std::uint32_t mode = 0; mode < 3; ++mode) {
    const VulkanDensifyScanConstants scan{mode, static_cast<std::uint32_t>(rows),
                                          static_cast<std::uint32_t>(block_count)};
    recording.Dispatch(resources.scan,
                       {{&row_counts, Access::kComputeRead},
                        {&offsets, Access::kComputeReadWrite},
                        {&blocks, Access::kComputeReadWrite}},
                       &scan, sizeof(scan), mode == 1 ? 1u : row_groups);
  }
  write.count = static_cast<std::uint32_t>(rows);
  write.next_count = static_cast<std::uint32_t>(next_rows);
  write.column_count = static_cast<std::uint32_t>(columns);
  recording.Dispatch(
      resources.write,
      {{&parameters, Access::kComputeRead},
       {&moments, Access::kComputeRead},
       {&densify, Access::kComputeRead},
       {&plans, Access::kComputeRead},
       {&offsets, Access::kComputeRead},
       {&next_parameters, Access::kComputeWrite},
       {&next_moments, Access::kComputeWrite},
       {&next_densify, Access::kComputeWrite}},
      &write, sizeof(write),
      vulkan::VulkanComputePipeline::GroupCount(rows, SplatDensifyKernels::kLineWorkgroupSize_));
  recording.MakeHostReadable(blocks);
  recording.SubmitAndWait();
  std::uint32_t written = 0;
  blocks.Read(&written, sizeof(written), block_count * sizeof(std::uint32_t));
  if (written != next_rows) {
    throw std::runtime_error("The densified row count does not match the decided growth.");
  }

  is_alternate_ = !is_alternate_;
  count_ = static_cast<Eigen::Index>(next_rows);
  resources.resident.set_parameters(&next_parameters);
  resources.resident.set_gradients(&gradient_buffer);
  resources.resident.set_densify(&next_densify);
  resources.resident.set_count(static_cast<int>(next_rows));
}

std::array<std::uint32_t, GaussianParameterUpdaterWithVulkan::kDensifyCounterCount_>
GaussianParameterUpdaterWithVulkan::Decide(const VulkanDensifyDecideConstants& constants,
                                           vulkan::VulkanBuffer& parameters,
                                           vulkan::VulkanBuffer& densify,
                                           vulkan::VulkanBuffer& plans,
                                           vulkan::VulkanBuffer& row_counts,
                                           vulkan::VulkanBuffer& counters) {
  Resources& resources = *resources_;
  using Access = vulkan::VulkanResourceAccess;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  recording.Fill(counters, 0, kDensifyCounterCount_ * sizeof(std::uint32_t));
  recording.Dispatch(resources.decide,
                     {{&parameters, Access::kComputeRead},
                      {&densify, Access::kComputeRead},
                      {&plans, Access::kComputeWrite},
                      {&row_counts, Access::kComputeWrite},
                      {&counters, Access::kComputeReadWrite}},
                     &constants, sizeof(constants),
                     vulkan::VulkanComputePipeline::GroupCount(
                         constants.count, SplatDensifyKernels::kLineWorkgroupSize_));
  recording.MakeHostReadable(counters);
  recording.SubmitAndWait();
  std::array<std::uint32_t, kDensifyCounterCount_> counts{};
  counters.Read(counts.data(), sizeof(counts));
  return counts;
}

std::vector<float> GaussianParameterUpdaterWithVulkan::ReadColumns(vulkan::VulkanBuffer& source,
                                                                   std::size_t column_count) {
  Resources& resources = *resources_;
  const std::size_t bytes = column_count * static_cast<std::size_t>(count_) * sizeof(float);
  const vulkan::VulkanBuffer& readable =
      source.is_host_readable() ? source : resources.buffers.Acquire(Resources::kReadback, bytes);
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  recording.PrepareHostRead(source, readable, bytes);
  recording.SubmitAndWait();
  std::vector<float> values(bytes / sizeof(float));
  readable.Read(values.data(), bytes);
  return values;
}

void GaussianParameterUpdaterWithVulkan::ReadParameters(domain::splat::GaussianSet* gaussians) {
  if (gaussians == nullptr) {
    throw std::invalid_argument("The Gaussian set must not be null.");
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  RequireLoaded("ReadParameters");
  const std::vector<float> values = ReadColumns(*resources_->resident.parameters(), ColumnCount());
  const Eigen::Index rows = count_;
  const std::size_t size = static_cast<std::size_t>(rows);
  gaussians->set_sh_degree(sh_degree_);
  gaussians->positions().resize(rows, 3);
  gaussians->log_scales().resize(rows, 3);
  gaussians->rotations().resize(rows, domain::splat::GaussianSet::kRotationColumnCount_);
  gaussians->logit_opacities().resize(rows);
  gaussians->sh_coefficients().resize(rows, sh_column_count_);
  SplatGaussianColumnTransferWithVulkan::Unpack(
      values, size, &gaussians->positions(), &gaussians->log_scales(), &gaussians->rotations(),
      &gaussians->logit_opacities(), &gaussians->sh_coefficients());
  const std::vector<float> statistics =
      ReadColumns(*resources_->resident.densify(), SplatDensifyKernels::kDensifyColumns_);
  core::geometry::SmoothingFilterBakeCalculator::Run(
      std::span<const float>(statistics)
          .subspan(SplatDensifyKernels::kSmoothingVarianceColumn_ * size, size),
      gaussians);
}

void GaussianParameterUpdaterWithVulkan::Read(domain::splat::GaussianSet* gaussians,
                                              domain::splat::AdamOptimizerState* state) {
  if (gaussians == nullptr || state == nullptr) {
    throw std::invalid_argument("The Gaussian set and optimizer state must not be null.");
  }
  ReadParameters(gaussians);
  const std::lock_guard<std::mutex> lock(mutex_);
  *state = domain::splat::AdamOptimizerState{};
  if (!is_started_) {
    return;
  }
  const Eigen::Index rows = count_;
  const std::size_t size = static_cast<std::size_t>(rows);
  const std::size_t bytes = ColumnCount() * size * sizeof(float);
  vulkan::VulkanBuffer& source =
      resources_->buffers.Acquire(CurrentSlot(Resources::kMoments), bytes);
  const std::vector<float> words = ReadColumns(source, ColumnCount());
  for (int moment = 0; moment < 2; ++moment) {
    const std::vector<float> values = UnpackMoments(words, moment == 0);
    domain::splat::GaussianParameterMoments& target =
        moment == 0 ? state->first_moments() : state->second_moments();
    target.positions().resize(rows, 3);
    target.log_scales().resize(rows, 3);
    target.rotations().resize(rows, domain::splat::GaussianSet::kRotationColumnCount_);
    target.logit_opacities().resize(rows);
    target.sh_coefficients().resize(rows, sh_column_count_);
    SplatGaussianColumnTransferWithVulkan::Unpack(
        values, size, &target.positions(), &target.log_scales(), &target.rotations(),
        &target.logit_opacities(), &target.sh_coefficients());
  }
  state->set_step_count(static_cast<int>(step_count_));
}

const VulkanResidentGaussians* GaussianParameterUpdaterWithVulkan::resident_gaussians() const {
  return is_loaded_ ? &resources_->resident : nullptr;
}

bool GaussianParameterUpdaterWithVulkan::Holds(const domain::splat::GaussianSet& gaussians) const {
  return is_loaded_ && gaussians.IsValid() && gaussians.size() == count_ &&
         gaussians.sh_degree() == sh_degree_ &&
         gaussians.sh_coefficients().cols() == sh_column_count_;
}

bool GaussianParameterUpdaterWithVulkan::AreGradientsResident(
    const domain::splat::GaussianSetGradients& gradients) {
  return gradients.positions().size() == 0 && gradients.log_scales().size() == 0 &&
         gradients.rotations().size() == 0 && gradients.logit_opacities().size() == 0 &&
         gradients.sh_coefficients().size() == 0;
}

void GaussianParameterUpdaterWithVulkan::RequireLoaded(const char* operation) const {
  if (!is_loaded_) {
    throw std::logic_error(std::string("GaussianParameterUpdaterWithVulkan::") + operation +
                           " needs a loaded Gaussian set.");
  }
}

std::vector<std::uint32_t> GaussianParameterUpdaterWithVulkan::PackMoments(
    const domain::splat::AdamOptimizerState& state, std::size_t rows, std::size_t columns) {
  const std::vector<float> first = FlattenColumns(state.first_moments(), rows, columns);
  const std::vector<float> second = FlattenColumns(state.second_moments(), rows, columns);
  std::vector<std::uint32_t> packed(first.size());
  for (std::size_t element = 0; element < packed.size(); ++element) {
    packed[element] =
        RoundToBFloat16(first[element]) | (RoundToBFloat16(second[element]) << kBFloat16Shift_);
  }
  return packed;
}

std::vector<float> GaussianParameterUpdaterWithVulkan::FlattenColumns(
    const domain::splat::GaussianParameterMoments& moments, std::size_t rows, std::size_t columns) {
  std::vector<float> values(rows * columns);
  const auto copy = [&values, rows](const float* data, Eigen::Index size, std::size_t column) {
    std::memcpy(values.data() + column * rows, data,
                static_cast<std::size_t>(size) * sizeof(float));
  };
  copy(moments.positions().data(), moments.positions().size(),
       VulkanResidentGaussians::kPositionColumn_);
  copy(moments.log_scales().data(), moments.log_scales().size(),
       VulkanResidentGaussians::kLogScaleColumn_);
  copy(moments.rotations().data(), moments.rotations().size(),
       VulkanResidentGaussians::kRotationColumn_);
  copy(moments.logit_opacities().data(), moments.logit_opacities().size(),
       VulkanResidentGaussians::kLogitOpacityColumn_);
  copy(moments.sh_coefficients().data(), moments.sh_coefficients().size(),
       VulkanResidentGaussians::kGeometryColumns_);
  return values;
}

std::uint32_t GaussianParameterUpdaterWithVulkan::RoundToBFloat16(float value) {
  std::uint32_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  if ((bits & kFloatExponentMask_) == kFloatExponentMask_) {
    return bits >> kBFloat16Shift_;
  }
  const std::uint32_t rounding = kBFloat16Halfway_ + ((bits >> kBFloat16Shift_) & 1u);
  return (bits + rounding) >> kBFloat16Shift_;
}

std::vector<float> GaussianParameterUpdaterWithVulkan::UnpackMoments(
    const std::vector<float>& words, bool is_first) {
  std::vector<float> values(words.size());
  for (std::size_t element = 0; element < words.size(); ++element) {
    std::uint32_t packed = 0;
    std::memcpy(&packed, &words[element], sizeof(packed));
    const std::uint32_t bits = is_first ? packed << kBFloat16Shift_ : packed & kBFloat16HighMask_;
    std::memcpy(&values[element], &bits, sizeof(bits));
  }
  return values;
}

std::size_t GaussianParameterUpdaterWithVulkan::ColumnCount() const {
  return VulkanResidentGaussians::kGeometryColumns_ + static_cast<std::size_t>(sh_column_count_);
}

int GaussianParameterUpdaterWithVulkan::ActiveShDegree() const {
  return limited_sh_degree_.has_value() ? std::min(sh_degree_, *limited_sh_degree_) : sh_degree_;
}

std::size_t GaussianParameterUpdaterWithVulkan::ActiveColumnCount() const {
  if (!limited_sh_degree_.has_value()) {
    return ColumnCount();
  }
  const std::size_t limited_sh_columns =
      static_cast<std::size_t>(domain::splat::GaussianSet::ShColumnCount(*limited_sh_degree_));
  return VulkanResidentGaussians::kGeometryColumns_ +
         std::min(static_cast<std::size_t>(sh_column_count_), limited_sh_columns);
}

std::string GaussianParameterUpdaterWithVulkan::backend_name() const {
  return "vulkan";
}

bool GaussianParameterUpdaterWithVulkan::IsOn(const vulkan::VulkanDevice& device) const {
  return device_.get() == &device;
}

}  // namespace phase::infrastructure::splat
