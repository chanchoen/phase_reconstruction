#include "infrastructure/splat/training/photometric_loss_calculator_with_vulkan.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "core/geometry/image/dssim_window_calculator.h"
#include "core/geometry/image/dssim_window_mass_calculator.h"
#include "infrastructure/splat/training/splat_optimization_kernels.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"

namespace phase::infrastructure::splat {

struct PhotometricLossCalculatorWithVulkan::Resources {
  enum Slot : std::size_t {
    kImages,
    kWindowMass,
    kTerms,
    kGradient,
    kGroupSums,
    kCodes,
    kWeightCodes,
    kWeights,
    kSlotCount
  };

  static vulkan::VulkanComputeKernelDescription ImagePass(const char* name,
                                                          vulkan::VulkanSpirv spirv,
                                                          std::vector<std::uint32_t> bindings,
                                                          std::uint32_t constant_bytes) {
    return {name,
            spirv,
            std::move(bindings),
            constant_bytes,
            {SplatOptimizationKernels::kImageWorkgroupWidth_,
             SplatOptimizationKernels::kImageWorkgroupHeight_}};
  }

  static std::vector<vulkan::VulkanBufferPoolSlot> Slots() {
    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    const VkBufferUsageFlags uploaded = storage | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    return {{uploaded, vulkan::VulkanMemoryKind::kDeviceLocal},
            {uploaded, vulkan::VulkanMemoryKind::kDeviceLocal},
            {storage, vulkan::VulkanMemoryKind::kDeviceLocal},
            {storage, vulkan::VulkanMemoryKind::kHostReadback},
            {storage, vulkan::VulkanMemoryKind::kHostReadback},
            {uploaded, vulkan::VulkanMemoryKind::kDeviceLocal},
            {uploaded, vulkan::VulkanMemoryKind::kDeviceLocal},
            {storage, vulkan::VulkanMemoryKind::kDeviceLocal}};
  }

  explicit Resources(vulkan::VulkanDevice& device)
      : moments_and_ssim_terms(
            device, ImagePass("photometric_loss_moments_and_ssim_terms",
                              SplatOptimizationKernels::MomentsAndSsimTerms(), {0, 1, 2, 3},
                              sizeof(VulkanPhotometricLossConstants))),
        smoothed_gradient(device, ImagePass("photometric_loss_smoothed_gradient",
                                            SplatOptimizationKernels::SmoothedGradient(), {0, 1, 2},
                                            sizeof(VulkanPhotometricLossConstants))),
        target_from_codes(device, ImagePass("photometric_target_from_codes",
                                            SplatOptimizationKernels::TargetFromCodes(), {0, 1},
                                            sizeof(VulkanPhotometricTargetConstants))),
        weight_from_codes(device, ImagePass("photometric_loss_weight_from_codes",
                                            SplatOptimizationKernels::WeightFromCodes(), {0, 1, 2},
                                            sizeof(VulkanPhotometricWeightConstants))),
        weighted_gradient(device, ImagePass("photometric_loss_weighted_gradient",
                                            SplatOptimizationKernels::WeightedGradient(), {0, 1},
                                            sizeof(VulkanPhotometricWeightConstants))),
        buffers(device.allocator(), Slots(), "photometric loss",
                [&device](vulkan::VulkanBuffer&& buffer) { device.Retire(std::move(buffer)); }),
        frames(device.queue(), 1),
        uploads(device.allocator(), vulkan::VulkanMemoryKind::kHostUpload) {}

  vulkan::VulkanComputeKernel moments_and_ssim_terms;
  vulkan::VulkanComputeKernel smoothed_gradient;
  vulkan::VulkanComputeKernel target_from_codes;
  vulkan::VulkanComputeKernel weight_from_codes;
  vulkan::VulkanComputeKernel weighted_gradient;
  vulkan::VulkanBufferPool buffers;
  vulkan::VulkanFrameRing frames;
  vulkan::VulkanStagingRing uploads;
  VulkanPhotometricLossConstants constants;
  std::vector<float> window_mass;
  VkBuffer uploaded_window_mass = VK_NULL_HANDLE;
  int mass_rows = 0;
  int mass_cols = 0;
};

PhotometricLossCalculatorWithVulkan::PhotometricLossCalculatorWithVulkan(
    std::shared_ptr<vulkan::VulkanDevice> device)
    : device_(std::move(device)) {
  if (device_ == nullptr) {
    throw std::invalid_argument("The Vulkan photometric loss needs a Vulkan device.");
  }
  resources_ = std::make_unique<Resources>(*device_);
}

PhotometricLossCalculatorWithVulkan::~PhotometricLossCalculatorWithVulkan() = default;

domain::frame::PhotometricLoss PhotometricLossCalculatorWithVulkan::Run(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target) {
  ValidateImages(rendered, target);
  const std::lock_guard<std::mutex> lock(mutex_);
  TargetInput input;
  input.image = &target;
  input.rows = static_cast<int>(target.red().rows());
  input.cols = static_cast<int>(target.red().cols());
  Resources& resources = *resources_;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  Record(recording, &rendered, nullptr, input, nullptr);
  recording.SubmitAndWait();
  return ReadLoss(true);
}

void PhotometricLossCalculatorWithVulkan::RecordOnDevice(
    vulkan::VulkanComputeRecording& recording, const vulkan::VulkanBuffer& rendered_planes,
    const domain::frame::RgbImage& codes, const domain::frame::LossWeightPlane& loss_weight,
    int rows, int cols, const vulkan::VulkanBuffer& image_gradient) {
  ValidateCodes(codes, loss_weight, rows, cols);
  ValidateDeviceInputs(rendered_planes, rows, cols, image_gradient);
  const std::lock_guard<std::mutex> lock(mutex_);
  TargetInput input;
  input.codes = &codes;
  input.loss_weight = loss_weight.size() > 0 ? &loss_weight : nullptr;
  input.rows = rows;
  input.cols = cols;
  Record(recording, nullptr, &rendered_planes, input, &image_gradient);
}

domain::frame::PhotometricLoss PhotometricLossCalculatorWithVulkan::ReadRecordedLoss() {
  const std::lock_guard<std::mutex> lock(mutex_);
  return ReadLoss(false);
}

void PhotometricLossCalculatorWithVulkan::ValidateDeviceInputs(
    const vulkan::VulkanBuffer& rendered_planes, int rows, int cols,
    const vulkan::VulkanBuffer& image_gradient) {
  const std::size_t plane_bytes =
      static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols) * sizeof(float);
  if (!rendered_planes.is_valid() || rendered_planes.byte_count() < 3 * plane_bytes ||
      !image_gradient.is_valid() ||
      image_gradient.byte_count() < kGradientPlaneCount_ * plane_bytes) {
    throw std::invalid_argument("The device images are smaller than the target.");
  }
}

void PhotometricLossCalculatorWithVulkan::ValidateCodes(
    const domain::frame::RgbImage& codes, const domain::frame::LossWeightPlane& loss_weight,
    int rows, int cols) {
  if (!codes.IsValid() || rows <= 0 || cols <= 0 || rows > codes.height() || cols > codes.width()) {
    throw std::invalid_argument("The target codes must cover the render size.");
  }
  if (loss_weight.size() > 0 &&
      (loss_weight.rows() != codes.height() || loss_weight.cols() != codes.width())) {
    throw std::invalid_argument("The loss weight plane must have the size of the target codes.");
  }
}

void PhotometricLossCalculatorWithVulkan::Record(vulkan::VulkanComputeRecording& recording,
                                                 const domain::frame::RenderedImage* rendered,
                                                 const vulkan::VulkanBuffer* rendered_planes,
                                                 const TargetInput& target,
                                                 const vulkan::VulkanBuffer* image_gradient) {
  const LossGrid grid = CalculateGrid(target.rows, target.cols);
  UpdateWindow(grid);
  UpdateConstants(grid);
  const LossBuffers buffers = AcquireBuffers(grid, target);
  last_planes_ = buffers.images;
  const vulkan::VulkanBuffer& gradient_target =
      image_gradient != nullptr ? *image_gradient : *buffers.gradient;
  RecordInputs(recording, rendered, rendered_planes, target, grid, buffers);
  RecordLossPasses(recording, grid, buffers, gradient_target);
  if (target.loss_weight != nullptr) {
    RecordWeightedGradient(recording, grid, buffers, gradient_target);
  }
  RecordOutputs(recording, grid, buffers, image_gradient);
  recorded_ = RecordedLoss{grid, buffers.group_sums, buffers.gradient};
}

domain::frame::PhotometricLoss PhotometricLossCalculatorWithVulkan::ReadLoss(bool reads_gradient) {
  if (recorded_.group_sums == nullptr) {
    throw std::logic_error("No recorded photometric loss to read.");
  }
  domain::frame::PhotometricLoss loss;
  if (reads_gradient) {
    loss.gradient() = ReadGradient(*recorded_.gradient, recorded_.grid);
  }
  AssignLossValues(ReadGroupSums(*recorded_.group_sums, recorded_.grid), recorded_.grid, &loss);
  return loss;
}

PhotometricLossCalculatorWithVulkan::LossGrid PhotometricLossCalculatorWithVulkan::CalculateGrid(
    int rows, int cols) {
  LossGrid grid;
  grid.rows = rows;
  grid.cols = cols;
  grid.plane_bytes =
      static_cast<std::size_t>(grid.rows) * static_cast<std::size_t>(grid.cols) * sizeof(float);
  grid.element_count = static_cast<double>(kColorChannels_) * static_cast<double>(grid.rows) *
                       static_cast<double>(grid.cols);
  grid.groups_x = vulkan::VulkanComputePipeline::GroupCount(
      static_cast<std::uint64_t>(grid.rows), SplatOptimizationKernels::kImageWorkgroupWidth_);
  grid.groups_y = vulkan::VulkanComputePipeline::GroupCount(
      static_cast<std::uint64_t>(grid.cols), SplatOptimizationKernels::kLossTileCols_);
  grid.group_count =
      static_cast<std::size_t>(grid.groups_x) * static_cast<std::size_t>(grid.groups_y);
  grid.pixel_groups_x = vulkan::VulkanComputePipeline::GroupCount(
      static_cast<std::uint64_t>(grid.rows), SplatOptimizationKernels::kImageWorkgroupWidth_);
  grid.pixel_groups_y = vulkan::VulkanComputePipeline::GroupCount(
      static_cast<std::uint64_t>(grid.cols), SplatOptimizationKernels::kImageWorkgroupHeight_);
  return grid;
}

void PhotometricLossCalculatorWithVulkan::UpdateWindow(const LossGrid& grid) {
  Resources& resources = *resources_;
  if (grid.rows == resources.mass_rows && grid.cols == resources.mass_cols) {
    return;
  }
  const std::optional<domain::frame::DssimWindow> window =
      core::geometry::DssimWindowCalculator::Run(grid.rows, grid.cols);
  if (!window.has_value()) {
    throw std::invalid_argument("The D-SSIM window needs a non-empty image.");
  }
  const std::array<double, domain::frame::DssimWindow::kSize_>& weights = window->weights();
  for (std::size_t index = 0; index < weights.size(); ++index) {
    resources.constants.window[index] = static_cast<float>(weights[index]);
  }
  resources.window_mass = core::geometry::DssimWindowMassCalculator::Run(*window);
  resources.mass_rows = grid.rows;
  resources.mass_cols = grid.cols;
  resources.uploaded_window_mass = VK_NULL_HANDLE;
}

void PhotometricLossCalculatorWithVulkan::UpdateConstants(const LossGrid& grid) {
  VulkanPhotometricLossConstants& constants = resources_->constants;
  constants.rows = grid.rows;
  constants.cols = grid.cols;
  constants.l1_weight = 1.0f - kDssimWeight_;
  constants.dssim_weight = kDssimWeight_;
  constants.l1_gradient_scale = static_cast<float>(1.0 / grid.element_count);
  constants.ssim_gradient_scale = static_cast<float>(-0.5 / grid.element_count);
  constants.c1 = static_cast<float>(kSsimLuminanceStability_);
  constants.c2 = static_cast<float>(kSsimContrastStability_);
  constants.l2_weight = kL2Weight_;
}

PhotometricLossCalculatorWithVulkan::LossBuffers
PhotometricLossCalculatorWithVulkan::AcquireBuffers(const LossGrid& grid,
                                                    const TargetInput& target) {
  vulkan::VulkanBufferPool& pool = resources_->buffers;
  LossBuffers buffers;
  buffers.images = &pool.Acquire(Resources::kImages, 2 * kColorChannels_ * grid.plane_bytes);
  buffers.window_mass = &pool.Acquire(Resources::kWindowMass, grid.plane_bytes);
  buffers.terms = &pool.Acquire(Resources::kTerms, kTermPlanes_ * grid.plane_bytes);
  buffers.gradient = &pool.Acquire(Resources::kGradient, kColorChannels_ * grid.plane_bytes);
  buffers.group_sums =
      &pool.Acquire(Resources::kGroupSums, kGroupSumTerms_ * grid.group_count * sizeof(float));
  if (target.codes != nullptr) {
    buffers.codes =
        &pool.Acquire(Resources::kCodes, WordAlignedBytes(target.codes->pixels().size()));
  }
  if (target.loss_weight != nullptr) {
    buffers.weight_codes =
        &pool.Acquire(Resources::kWeightCodes,
                      WordAlignedBytes(static_cast<std::size_t>(target.loss_weight->size())));
    buffers.weights = &pool.Acquire(Resources::kWeights, grid.plane_bytes);
  }
  return buffers;
}

void PhotometricLossCalculatorWithVulkan::RecordInputs(vulkan::VulkanComputeRecording& recording,
                                                       const domain::frame::RenderedImage* rendered,
                                                       const vulkan::VulkanBuffer* rendered_planes,
                                                       const TargetInput& target,
                                                       const LossGrid& grid,
                                                       const LossBuffers& buffers) {
  if (rendered_planes != nullptr) {
    recording.Copy(*rendered_planes, *buffers.images, kColorChannels_ * grid.plane_bytes);
  } else {
    UploadColorPlanes(recording, *rendered, 0, grid, *buffers.images);
  }
  if (target.codes != nullptr) {
    RecordTargetFromCodes(recording, *target.codes, grid, buffers);
  } else {
    UploadColorPlanes(recording, *target.image, kColorChannels_, grid, *buffers.images);
  }
  if (target.loss_weight != nullptr) {
    RecordWeightFromCodes(recording, *target.loss_weight, grid, buffers);
  }
  Resources& resources = *resources_;
  if (resources.uploaded_window_mass != buffers.window_mass->buffer()) {
    recording.Upload(*buffers.window_mass, resources.window_mass.data(), grid.plane_bytes);
    resources.uploaded_window_mass = buffers.window_mass->buffer();
  }
}

void PhotometricLossCalculatorWithVulkan::RecordTargetFromCodes(
    vulkan::VulkanComputeRecording& recording, const domain::frame::RgbImage& codes,
    const LossGrid& grid, const LossBuffers& buffers) {
  const std::vector<std::uint8_t>& pixels = codes.pixels();
  recording.Upload(*buffers.codes, pixels.data(), pixels.size());
  VulkanPhotometricTargetConstants constants;
  constants.source_width = codes.width();
  constants.source_height = codes.height();
  constants.rows = grid.rows;
  constants.cols = grid.cols;
  constants.first_plane = static_cast<std::uint32_t>(kColorChannels_);
  using Access = vulkan::VulkanResourceAccess;
  recording.Dispatch(
      resources_->target_from_codes,
      {{buffers.codes, Access::kComputeRead}, {buffers.images, Access::kComputeWrite}}, &constants,
      sizeof(constants), grid.pixel_groups_x, grid.pixel_groups_y);
}

void PhotometricLossCalculatorWithVulkan::RecordWeightFromCodes(
    vulkan::VulkanComputeRecording& recording, const domain::frame::LossWeightPlane& loss_weight,
    const LossGrid& grid, const LossBuffers& buffers) {
  recording.Upload(*buffers.weight_codes, loss_weight.data(),
                   static_cast<std::size_t>(loss_weight.size()));
  VulkanPhotometricWeightConstants constants;
  constants.source_width = static_cast<std::int32_t>(loss_weight.cols());
  constants.source_height = static_cast<std::int32_t>(loss_weight.rows());
  constants.rows = grid.rows;
  constants.cols = grid.cols;
  using Access = vulkan::VulkanResourceAccess;
  recording.Dispatch(resources_->weight_from_codes,
                     {{buffers.weight_codes, Access::kComputeRead},
                      {buffers.images, Access::kComputeReadWrite},
                      {buffers.weights, Access::kComputeWrite}},
                     &constants, sizeof(constants), grid.pixel_groups_x, grid.pixel_groups_y);
}

std::size_t PhotometricLossCalculatorWithVulkan::WordAlignedBytes(std::size_t bytes) {
  const std::size_t word = sizeof(std::uint32_t);
  return (bytes + word - 1) / word * word;
}

void PhotometricLossCalculatorWithVulkan::UploadColorPlanes(
    vulkan::VulkanComputeRecording& recording, const domain::frame::RenderedImage& image,
    std::size_t first_plane, const LossGrid& grid, vulkan::VulkanBuffer& destination) {
  const Eigen::MatrixXf* planes[kColorChannels_] = {&image.red(), &image.green(), &image.blue()};
  for (std::size_t channel = 0; channel < kColorChannels_; ++channel) {
    recording.Upload(destination, planes[channel]->data(), grid.plane_bytes,
                     (first_plane + channel) * grid.plane_bytes);
  }
}

void PhotometricLossCalculatorWithVulkan::RecordLossPasses(
    vulkan::VulkanComputeRecording& recording, const LossGrid& grid, const LossBuffers& buffers,
    const vulkan::VulkanBuffer& gradient_target) {
  Resources& resources = *resources_;
  const std::uint32_t bytes = sizeof(resources.constants);
  using Access = vulkan::VulkanResourceAccess;
  recording.Dispatch(resources.moments_and_ssim_terms,
                     {{buffers.images, Access::kComputeRead},
                      {buffers.window_mass, Access::kComputeRead},
                      {buffers.terms, Access::kComputeWrite},
                      {buffers.group_sums, Access::kComputeWrite}},
                     &resources.constants, bytes, grid.groups_x, grid.groups_y);
  recording.Dispatch(resources.smoothed_gradient,
                     {{buffers.images, Access::kComputeRead},
                      {buffers.terms, Access::kComputeRead},
                      {&gradient_target, Access::kComputeWrite}},
                     &resources.constants, bytes, grid.groups_x, grid.groups_y);
}

void PhotometricLossCalculatorWithVulkan::RecordWeightedGradient(
    vulkan::VulkanComputeRecording& recording, const LossGrid& grid, const LossBuffers& buffers,
    const vulkan::VulkanBuffer& gradient_target) {
  VulkanPhotometricWeightConstants constants;
  constants.rows = grid.rows;
  constants.cols = grid.cols;
  using Access = vulkan::VulkanResourceAccess;
  recording.Dispatch(
      resources_->weighted_gradient,
      {{buffers.weights, Access::kComputeRead}, {&gradient_target, Access::kComputeReadWrite}},
      &constants, sizeof(constants), grid.pixel_groups_x, grid.pixel_groups_y);
}

void PhotometricLossCalculatorWithVulkan::RecordOutputs(
    vulkan::VulkanComputeRecording& recording, const LossGrid& grid, const LossBuffers& buffers,
    const vulkan::VulkanBuffer* image_gradient) {
  if (image_gradient != nullptr) {
    recording.Fill(*image_gradient, 0, grid.plane_bytes, kColorChannels_ * grid.plane_bytes);
  } else {
    recording.MakeHostReadable(*buffers.gradient);
  }
  recording.MakeHostReadable(*buffers.group_sums);
}

domain::frame::RenderedImage PhotometricLossCalculatorWithVulkan::ReadGradient(
    vulkan::VulkanBuffer& gradient, const LossGrid& grid) {
  domain::frame::RenderedImage image;
  Eigen::MatrixXf* planes[kColorChannels_] = {&image.red(), &image.green(), &image.blue()};
  for (std::size_t channel = 0; channel < kColorChannels_; ++channel) {
    planes[channel]->resize(grid.rows, grid.cols);
    gradient.Read(planes[channel]->data(), grid.plane_bytes, channel * grid.plane_bytes);
  }
  return image;
}

PhotometricLossCalculatorWithVulkan::GroupSums PhotometricLossCalculatorWithVulkan::ReadGroupSums(
    vulkan::VulkanBuffer& group_sums, const LossGrid& grid) {
  std::vector<float> values(kGroupSumTerms_ * grid.group_count);
  group_sums.Read(values.data(), values.size() * sizeof(float));
  GroupSums sums;
  for (std::size_t group = 0; group < grid.group_count; ++group) {
    const std::size_t base = kGroupSumTerms_ * group;
    sums.ssim += static_cast<double>(values[base]);
    sums.absolute += static_cast<double>(values[base + 1]);
    sums.squared += static_cast<double>(values[base + 2]);
  }
  return sums;
}

void PhotometricLossCalculatorWithVulkan::AssignLossValues(const GroupSums& sums,
                                                           const LossGrid& grid,
                                                           domain::frame::PhotometricLoss* loss) {
  loss->set_mean_squared_error(sums.squared / grid.element_count);
  loss->set_l1_value(sums.absolute / grid.element_count);
  loss->set_dssim_value(0.5 * (1.0 - sums.ssim / grid.element_count));
  const double weight = static_cast<double>(kDssimWeight_);
  loss->set_value((1.0 - weight) * loss->l1_value() + weight * loss->dssim_value() +
                  static_cast<double>(kL2Weight_) * loss->mean_squared_error());
}

void PhotometricLossCalculatorWithVulkan::ValidateImages(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target) {
  if (!rendered.IsComparableTo(target)) {
    throw std::invalid_argument("Rendered and target images must be non-empty and equal in size.");
  }
}

std::string PhotometricLossCalculatorWithVulkan::backend_name() const {
  return "vulkan";
}

const vulkan::VulkanBuffer* PhotometricLossCalculatorWithVulkan::last_planes() const {
  return last_planes_;
}

}  // namespace phase::infrastructure::splat
