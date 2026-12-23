#include "infrastructure/splat/training/splat_rasterizer_with_vulkan.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "infrastructure/splat/preparation/rasterization_input_validator_with_exception.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/splat/training/gaussian_parameter_updater_with_vulkan.h"
#include "infrastructure/splat/training/photometric_loss_calculator_with_vulkan.h"
#include "infrastructure/splat/training/splat_raster_passes_with_vulkan.h"
#include "infrastructure/splat/training/splat_structure_scorer_with_vulkan.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"

namespace phase::infrastructure::splat {
class SplatRasterizerWithVulkan::ForwardCache final : public core::ports::SplatRasterizerCache {
 public:
  explicit ForwardCache(std::uint64_t generation) : generation_(generation) {}

  std::uint64_t generation() const { return generation_; }

 private:
  std::uint64_t generation_;
};

std::shared_ptr<SplatRasterizerWithVulkan> SplatRasterizerWithVulkan::Create(
    std::string* unavailable_reason) {
  std::shared_ptr<vulkan::VulkanDevice> device = CreateDevice(unavailable_reason);
  if (device == nullptr) {
    return nullptr;
  }
  return std::make_shared<SplatRasterizerWithVulkan>(std::move(device));
}

std::shared_ptr<vulkan::VulkanDevice> SplatRasterizerWithVulkan::CreateDevice(
    std::string* unavailable_reason) {
  vulkan::VulkanDeviceOptions options;
  options.set_pipeline_cache_name(kPipelineCacheName_);
  options.set_uses_metal_argument_buffers(false);
  return vulkan::VulkanDevice::Create(options, unavailable_reason);
}

SplatRasterizerWithVulkan::SplatRasterizerWithVulkan(std::shared_ptr<vulkan::VulkanDevice> device,
                                                     VulkanSplatRasterizerOptions options)
    : device_(std::move(device)), options_(options) {
  if (device_ == nullptr) {
    throw std::invalid_argument("The Vulkan rasterizer needs a Vulkan device.");
  }
}

SplatRasterizerWithVulkan::~SplatRasterizerWithVulkan() {
  try {
    WaitForSubmissions();
  } catch (...) {}
}

void SplatRasterizerWithVulkan::WaitForSubmissions() const {
  if (raster_ != nullptr) {
    raster_->WaitForSubmissions();
  }
}

domain::splat::SplatRasterizerMemoryBudget SplatRasterizerWithVulkan::memory_budget() const {
  domain::splat::SplatRasterizerMemoryBudget budget;
  budget.set_bytes(device_->allocator().DeviceLocalBudget().budget_bytes());
  budget.set_covers_host_memory(device_->handles().is_unified_memory());
  budget.set_tile_entry_bytes_bound(options_.tile_entry_band_bytes());
  return budget;
}

void SplatRasterizerWithVulkan::ReleaseCachedMemory() {
  const std::lock_guard<std::mutex> lock(mutex_);
  WaitForSubmissions();
  if (preparation_ != nullptr) {
    preparation_->ReleaseBuffers();
  }
  if (raster_ != nullptr) {
    raster_->ReleaseBuffers();
  }
  device_->CollectRetired();
}

SplatPreparationPassWithVulkan& SplatRasterizerWithVulkan::Prepare(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  PrepareInputs(gaussians, camera, settings);
  preparation_->Run(camera, settings);
  return *preparation_;
}

void SplatRasterizerWithVulkan::PrepareInputs(const domain::splat::GaussianSet& gaussians,
                                              const domain::frame::PinholeCamera& camera,
                                              const domain::splat::RenderSettings& settings) {
  RasterizationInputValidatorWithException::Run(gaussians, camera, settings);
  WaitForSubmissions();
  if (preparation_ == nullptr) {
    preparation_ = std::make_unique<SplatPreparationPassWithVulkan>(
        *device_, options_.tile_entry_band_bytes() /
                      VulkanSplatRasterizerOptions::kTileEntryBandBytesPerEntry_);
    preparation_->set_tile_culling(true);
  }
  if (raster_ == nullptr) {
    raster_ = std::make_unique<SplatRasterPassesWithVulkan>(*device_);
  }
  if (resident_updater_ != nullptr) {
    preparation_->UseGaussians(ResidentOf(gaussians));
  } else {
    preparation_->UploadGaussians(gaussians);
  }
  ++preparation_generation_;
  raster_->InvalidateForwardCheckpoints();
}

bool SplatRasterizerWithVulkan::BindResidentParameters(
    core::ports::GaussianParameterUpdater* updater) {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (updater == nullptr) {
    resident_updater_ = nullptr;
    return true;
  }
  GaussianParameterUpdaterWithVulkan* vulkan_updater =
      dynamic_cast<GaussianParameterUpdaterWithVulkan*>(updater);
  if (vulkan_updater == nullptr || !vulkan_updater->IsOn(*device_)) {
    return false;
  }
  resident_updater_ = vulkan_updater;
  return true;
}

const VulkanResidentGaussians& SplatRasterizerWithVulkan::ResidentOf(
    const domain::splat::GaussianSet& gaussians) const {
  if (resident_updater_ == nullptr) {
    throw std::logic_error("The Vulkan loss and backward need bound resident parameters.");
  }
  const VulkanResidentGaussians* resident = resident_updater_->resident_gaussians();
  if (resident == nullptr || !resident_updater_->Holds(gaussians)) {
    throw std::invalid_argument(
        "The bound resident Gaussians do not have the shape of the given set.");
  }
  return *resident;
}

std::unique_ptr<core::ports::PhotometricLossCalculator>
SplatRasterizerWithVulkan::CreatePhotometricLossCalculator() {
  return std::make_unique<PhotometricLossCalculatorWithVulkan>(device_);
}

std::unique_ptr<core::ports::GaussianParameterUpdater>
SplatRasterizerWithVulkan::CreateGaussianParameterUpdater() {
  return std::make_unique<GaussianParameterUpdaterWithVulkan>(device_);
}

std::optional<core::ports::SplatRasterizerForwardResult> SplatRasterizerWithVulkan::Forward(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  const std::lock_guard<std::mutex> lock(mutex_);
  SplatPreparationPassWithVulkan& prepared = Prepare(gaussians, camera, settings);
  return CompleteForward(prepared, raster_->Composite(prepared, settings));
}

std::optional<core::ports::SplatRasterizerForwardResult> SplatRasterizerWithVulkan::ForwardGiven(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  const std::lock_guard<std::mutex> lock(mutex_);
  GaussianParameterUpdaterWithVulkan* const bound = resident_updater_;
  resident_updater_ = nullptr;
  try {
    SplatPreparationPassWithVulkan& prepared = Prepare(gaussians, camera, settings);
    std::optional<core::ports::SplatRasterizerForwardResult> result =
        CompleteForward(prepared, raster_->Composite(prepared, settings));
    resident_updater_ = bound;
    return result;
  } catch (...) {
    resident_updater_ = bound;
    throw;
  }
}

std::optional<core::ports::SplatRasterizerForwardResult> SplatRasterizerWithVulkan::ForwardOnDevice(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  const std::lock_guard<std::mutex> lock(mutex_);
  PrepareInputs(gaussians, camera, settings);
  vulkan::VulkanComputeRecording recording(*device_, raster_->frames(), raster_->uploads());
  preparation_->Record(recording, camera, settings);
  raster_->RecordCompositeOnDevice(recording, *preparation_, settings);
  recording.Submit();
  core::ports::SplatRasterizerForwardResult result;
  result.set_cache(std::make_shared<const ForwardCache>(preparation_generation_));
  return result;
}

core::ports::SplatRasterizerForwardResult SplatRasterizerWithVulkan::CompleteForward(
    const SplatPreparationPassWithVulkan& prepared, domain::frame::RenderedImage image) {
  core::ports::SplatRasterizerForwardResult result;
  result.image() = std::move(image);
  result.set_cache(std::make_shared<const ForwardCache>(preparation_generation_));
  RecordWorkload(prepared);
  return result;
}

std::shared_ptr<domain::splat::SplatContributions> SplatRasterizerWithVulkan::Contributions(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings,
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
    const domain::splat::SplatContributionRowData& row_data) {
  if (label_image.size() > 0 && (label_image.rows() != settings.image_height() ||
                                 label_image.cols() != settings.image_width())) {
    throw std::invalid_argument("The label image does not match the render size.");
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  SplatPreparationPassWithVulkan& prepared = Prepare(gaussians, camera, settings);
  std::shared_ptr<domain::splat::SplatContributions> result =
      std::make_shared<domain::splat::SplatContributions>(
          raster_->Contributions(prepared, settings, gaussians.size(), label_image, row_data,
                                 options_.contribution_weight_bytes()));
  RecordWorkload(prepared);
  return result;
}

std::optional<core::ports::SplatRasterizerLossAndBackwardResult>
SplatRasterizerWithVulkan::LossAndBackward(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings,
    std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
    const domain::frame::RgbImage& codes, const domain::frame::LossWeightPlane& loss_weight) {
  const std::lock_guard<std::mutex> lock(mutex_);
  RasterizationInputValidatorWithException::Run(gaussians, camera, settings);
  if (!IsCurrentFrame(cache)) {
    return std::nullopt;
  }
  return RunLossAndBackward(gaussians, camera, settings, LossTarget{&codes, &loss_weight});
}

core::ports::SplatRasterizerLossAndBackwardResult SplatRasterizerWithVulkan::RunLossAndBackward(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, const LossTarget& target) {
  const VulkanResidentGaussians& resident = ResidentOf(gaussians);
  if (preparation_->band_count() == 1) {
    core::ports::SplatRasterizerLossAndBackwardResult result;
    if (TryLossAndBackwardOnDevice(gaussians, camera, settings, target, resident, &result)) {
      return result;
    }
  }
  return RunLossAndBackwardInBands(gaussians, camera, settings, target, resident);
}

bool SplatRasterizerWithVulkan::TryLossAndBackwardOnDevice(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, const LossTarget& target,
    const VulkanResidentGaussians& resident,
    core::ports::SplatRasterizerLossAndBackwardResult* result) {
  vulkan::VulkanComputeRecording recording(*device_, raster_->frames(), raster_->uploads());
  RecordDeviceLoss(recording, settings, target);
  raster_->RecordBackwardOnDevice(recording, gaussians, camera, settings, *preparation_, resident);
  preparation_->RecordCountReadback(recording);
  recording.SubmitAndWait();
  const SplatProjectionCounts counts = preparation_->ReadDeviceCounts();
  if (preparation_->ExceedsEntryCapacity(counts)) {
    preparation_->BinInBands(counts);
    raster_->CompositeOnDevice(*preparation_, settings);
    return false;
  }
  RecordWorkload(*preparation_);
  result->loss() = DeviceLoss().ReadRecordedLoss();
  if (settings.collects_camera_pose_gradient()) {
    result->gradients().set_camera_pose(raster_->ReadCameraPose());
  }
  ScoreStructure(camera, settings, resident);
  return true;
}

void SplatRasterizerWithVulkan::RecordDeviceLoss(vulkan::VulkanComputeRecording& recording,
                                                 const domain::splat::RenderSettings& settings,
                                                 const LossTarget& target) {
  PhotometricLossCalculatorWithVulkan& loss = DeviceLoss();
  const vulkan::VulkanBuffer& image_gradient =
      raster_->DeviceImageGradient(settings.image_width(), settings.image_height());
  loss.RecordOnDevice(recording, raster_->forward_image(), *target.codes, *target.loss_weight,
                      settings.image_height(), settings.image_width(), image_gradient);
}

core::ports::SplatRasterizerLossAndBackwardResult
SplatRasterizerWithVulkan::RunLossAndBackwardInBands(const domain::splat::GaussianSet& gaussians,
                                                     const domain::frame::PinholeCamera& camera,
                                                     const domain::splat::RenderSettings& settings,
                                                     const LossTarget& target,
                                                     const VulkanResidentGaussians& resident) {
  {
    vulkan::VulkanComputeRecording recording(*device_, raster_->frames(), raster_->uploads());
    RecordDeviceLoss(recording, settings, target);
    recording.SubmitAndWait();
  }
  core::ports::SplatRasterizerLossAndBackwardResult result;
  result.loss() = DeviceLoss().ReadRecordedLoss();
  result.gradients() =
      raster_->BackwardFromDeviceGradient(gaussians, camera, settings, *preparation_, resident);
  RecordWorkload(*preparation_);
  ScoreStructure(camera, settings, resident);
  return result;
}

void SplatRasterizerWithVulkan::ScoreStructure(const domain::frame::PinholeCamera& camera,
                                               const domain::splat::RenderSettings& settings,
                                               const VulkanResidentGaussians& resident) {
  if (!settings.scores_structure() || resident.densify() == nullptr ||
      DeviceLoss().last_planes() == nullptr) {
    return;
  }
  if (structure_scorer_ == nullptr) {
    structure_scorer_ = std::make_unique<SplatStructureScorerWithVulkan>(*device_);
  }
  const std::size_t count = static_cast<std::size_t>(resident.count());
  structure_scorer_->Run(
      *DeviceLoss().last_planes(), PhotometricLossCalculatorWithVulkan::kTargetPlane_,
      settings.image_height(), settings.image_width(), resident, raster_->mean_pixels(count),
      raster_->sorted_slots(count), camera, settings);
}

bool SplatRasterizerWithVulkan::IsCurrentFrame(
    const std::shared_ptr<const core::ports::SplatRasterizerCache>& cache) const {
  const std::shared_ptr<const ForwardCache> forward_cache =
      std::dynamic_pointer_cast<const ForwardCache>(cache);
  if (cache != nullptr && forward_cache == nullptr) {
    throw std::invalid_argument("The rasterization cache comes from a different backend.");
  }
  return forward_cache != nullptr && preparation_ != nullptr && raster_ != nullptr &&
         forward_cache->generation() == preparation_generation_;
}

PhotometricLossCalculatorWithVulkan& SplatRasterizerWithVulkan::DeviceLoss() {
  if (device_loss_ == nullptr) {
    device_loss_ = std::make_unique<PhotometricLossCalculatorWithVulkan>(device_);
  }
  return *device_loss_;
}

core::ports::SplatRasterizerWorkload SplatRasterizerWithVulkan::last_workload() const {
  return workload_;
}

void SplatRasterizerWithVulkan::RecordWorkload(const SplatPreparationPassWithVulkan& prepared) {
  const std::size_t tile_entry_count =
      static_cast<std::size_t>(prepared.last_timings().tile_entry_count());
  workload_.set_tile_entry_count(tile_entry_count);
  workload_.set_band_count(prepared.band_count());
  const std::size_t gaussian_count = static_cast<std::size_t>(prepared.gaussian_count());
  workload_.set_gaussian_count(gaussian_count);
  const std::size_t device_allocated_bytes = device_->allocator().DeviceLocalBudget().usage_bytes();
  workload_.set_device_allocated_bytes(device_allocated_bytes);
  workload_.set_device_peak_allocated_bytes(
      std::max(workload_.device_peak_allocated_bytes(), device_allocated_bytes));
  workload_.set_max_tile_entries_per_gaussian(
      std::max(workload_.max_tile_entries_per_gaussian(),
               gaussian_count == 0
                   ? 0.0
                   : static_cast<double>(tile_entry_count) / static_cast<double>(gaussian_count)));
}

std::size_t VulkanSplatRasterizerOptions::tile_entry_band_bytes() const {
  return tile_entry_band_bytes_;
}

void VulkanSplatRasterizerOptions::set_tile_entry_band_bytes(std::size_t tile_entry_band_bytes) {
  tile_entry_band_bytes_ = tile_entry_band_bytes;
}

std::size_t VulkanSplatRasterizerOptions::contribution_weight_bytes() const {
  return contribution_weight_bytes_;
}

void VulkanSplatRasterizerOptions::set_contribution_weight_bytes(
    std::size_t contribution_weight_bytes) {
  contribution_weight_bytes_ = contribution_weight_bytes;
}

std::string SplatRasterizerWithVulkan::backend_name() const {
  return "vulkan";
}

const std::string& SplatRasterizerWithVulkan::device_name() const {
  return device_->device_name();
}

const std::shared_ptr<vulkan::VulkanDevice>& SplatRasterizerWithVulkan::device() const {
  return device_;
}

}  // namespace phase::infrastructure::splat
