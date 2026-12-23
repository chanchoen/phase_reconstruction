#include "infrastructure/sfm/vulkan/image_feature_extractor_with_vulkan.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <tuple>
#include <utility>

#include "core/geometry/image/gray_image_calculator.h"
#include "infrastructure/sfm/vulkan/image_feature_gpu_types.h"
#include "infrastructure/sfm/vulkan/image_feature_kernels.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"

namespace phase::infrastructure::sfm {

struct ImageFeatureExtractorWithVulkan::Resources {
  enum Slot : std::size_t {
    kGrayImage,
    kBlurWeights,
    kBlurScratch,
    kCandidateCount,
    kCandidates,
    kKeypoints,
    kFeatures,
    kOrientations,
    kDescriptorBins,
    kFirstOctave,
    kSlotCount = kFirstOctave + ScaleSpaceLayoutCalculator::kMaxOctaveCount_
  };

  static constexpr std::uint32_t kGrayImageBinding_ = PHASE_SFM_GRAY_IMAGE_BINDING;
  static constexpr std::uint32_t kSourceLevelBinding_ = PHASE_SFM_SOURCE_LEVEL_BINDING;
  static constexpr std::uint32_t kDestinationLevelBinding_ = PHASE_SFM_DESTINATION_LEVEL_BINDING;
  static constexpr std::uint32_t kBlurWeightBinding_ = PHASE_SFM_BLUR_WEIGHT_BINDING;
  static constexpr std::uint32_t kCandidateCountBinding_ = PHASE_SFM_CANDIDATE_COUNT_BINDING;
  static constexpr std::uint32_t kCandidateBinding_ = PHASE_SFM_CANDIDATE_BINDING;
  static constexpr std::uint32_t kKeypointBinding_ = PHASE_SFM_KEYPOINT_BINDING;
  static constexpr std::uint32_t kFeatureBinding_ = PHASE_SFM_FEATURE_BINDING;
  static constexpr std::uint32_t kOrientationBinding_ = PHASE_SFM_ORIENTATION_BINDING;
  static constexpr std::uint32_t kDescriptorBinBinding_ = PHASE_SFM_DESCRIPTOR_BIN_BINDING;

  static std::vector<vulkan::VulkanBufferPoolSlot> Slots() {
    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    const VkBufferUsageFlags resident =
        storage | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    std::vector<vulkan::VulkanBufferPoolSlot> slots(
        kSlotCount, {resident, vulkan::VulkanMemoryKind::kDeviceLocal});
    slots[kCandidateCount] = {storage | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                              vulkan::VulkanMemoryKind::kHostReadback};
    slots[kCandidates] = {storage, vulkan::VulkanMemoryKind::kHostReadback};
    slots[kFeatures] = {storage, vulkan::VulkanMemoryKind::kHostReadback};
    return slots;
  }

  static vulkan::VulkanComputeKernelDescription Description(
      const char* name, const vulkan::VulkanSpirv& spirv,
      const std::vector<std::uint32_t>& bindings) {
    return {name, spirv, bindings, sizeof(VulkanScaleSpaceConstants)};
  }

  explicit Resources(vulkan::VulkanDevice& device)
      : upsample(device, Description("sift_upsample", ImageFeatureKernels::UpsampleGrayImage(),
                                     {kGrayImageBinding_, kDestinationLevelBinding_})),
        blur_rows(device, Description("sift_blur_rows", ImageFeatureKernels::BlurRows(),
                                      {kSourceLevelBinding_, kDestinationLevelBinding_,
                                       kBlurWeightBinding_})),
        blur_columns(device, Description("sift_blur_columns", ImageFeatureKernels::BlurColumns(),
                                         {kSourceLevelBinding_, kDestinationLevelBinding_,
                                          kBlurWeightBinding_})),
        downsample(device, Description("sift_downsample", ImageFeatureKernels::DownsampleLevel(),
                                       {kSourceLevelBinding_, kDestinationLevelBinding_})),
        detect(device,
               Description("sift_detect", ImageFeatureKernels::DetectExtrema(),
                           {kSourceLevelBinding_, kCandidateCountBinding_, kCandidateBinding_})),
        orient(device,
               Description("sift_orient", ImageFeatureKernels::OrientKeypoints(),
                           {kSourceLevelBinding_, kKeypointBinding_, kOrientationBinding_})),
        accumulate(device,
                   Description("sift_accumulate", ImageFeatureKernels::AccumulateDescriptorCells(),
                               {kSourceLevelBinding_, kKeypointBinding_, kOrientationBinding_,
                                kDescriptorBinBinding_})),
        encode(device,
               Description("sift_encode", ImageFeatureKernels::EncodeDescriptors(),
                           {kFeatureBinding_, kOrientationBinding_, kDescriptorBinBinding_})),
        buffers(device.allocator(), Slots(), "image feature extraction"),
        frames(device.queue(), 1),
        uploads(device.allocator(), vulkan::VulkanMemoryKind::kHostUpload) {}

  vulkan::VulkanComputeKernel upsample;
  vulkan::VulkanComputeKernel blur_rows;
  vulkan::VulkanComputeKernel blur_columns;
  vulkan::VulkanComputeKernel downsample;
  vulkan::VulkanComputeKernel detect;
  vulkan::VulkanComputeKernel orient;
  vulkan::VulkanComputeKernel accumulate;
  vulkan::VulkanComputeKernel encode;
  vulkan::VulkanBufferPool buffers;
  vulkan::VulkanFrameRing frames;
  vulkan::VulkanStagingRing uploads;
  vulkan::VulkanBuffer* slots[kSlotCount] = {};
};

ImageFeatureExtractorWithVulkan::ImageFeatureExtractorWithVulkan(
    std::shared_ptr<StructureFromMotionDevice> device)
    : device_(std::move(device)) {
  if (device_ == nullptr) {
    throw std::invalid_argument("The feature extractor needs a structure from motion device.");
  }
}

std::vector<domain::sfm::ImageFeatures> ImageFeatureExtractorWithVulkan::Run(
    const std::vector<domain::frame::RgbImage>& images, std::size_t max_keypoint_count,
    std::stop_token stop_token) {
  std::vector<domain::sfm::ImageFeatures> features;
  if (images.empty()) {
    return features;
  }
  const std::shared_ptr<vulkan::VulkanDevice> device = device_->Acquire();
  Resources resources(*device);
  features.reserve(images.size());
  for (const auto& image : images) {
    if (stop_token.stop_requested()) {
      break;
    }
    features.push_back(ExtractImage(*device, image, max_keypoint_count, &resources));
  }
  resources.frames.WaitAll();
  return features;
}

domain::sfm::ImageFeatures ImageFeatureExtractorWithVulkan::ExtractImage(
    vulkan::VulkanDevice& device, const domain::frame::RgbImage& image,
    std::size_t max_keypoint_count, Resources* resources) {
  if (!image.IsValid() || max_keypoint_count == 0) {
    return domain::sfm::ImageFeatures();
  }
  const ScaleSpaceLayout layout = ScaleSpaceLayoutCalculator::Run(
      static_cast<std::uint32_t>(image.width()), static_cast<std::uint32_t>(image.height()));
  if (layout.octaves().empty()) {
    return domain::sfm::ImageFeatures();
  }
  AcquireBuffers(layout, static_cast<std::size_t>(image.width()) * image.height(),
                 max_keypoint_count, resources);
  DetectCandidates(device, image, layout, resources);
  const std::vector<Keypoint> keypoints =
      SelectKeypoints(ReadCandidates(layout, *resources), max_keypoint_count);
  if (keypoints.empty()) {
    return domain::sfm::ImageFeatures();
  }
  DescribeKeypoints(device, layout, keypoints, resources);
  return ReadFeatures(layout, keypoints, *resources);
}

void ImageFeatureExtractorWithVulkan::AcquireBuffers(const ScaleSpaceLayout& layout,
                                                     std::size_t image_pixel_count,
                                                     std::size_t max_keypoint_count,
                                                     Resources* resources) {
  const std::size_t float_bytes = sizeof(float);
  const std::size_t word_bytes = sizeof(std::uint32_t);
  vulkan::VulkanBufferPool& buffers = resources->buffers;
  resources->slots[Resources::kGrayImage] =
      &buffers.Acquire(Resources::kGrayImage, image_pixel_count * float_bytes);
  resources->slots[Resources::kBlurWeights] =
      &buffers.Acquire(Resources::kBlurWeights, layout.blur_weights().size() * float_bytes);
  resources->slots[Resources::kBlurScratch] = &buffers.Acquire(
      Resources::kBlurScratch, layout.octaves().front().PixelCount() * float_bytes);
  resources->slots[Resources::kCandidateCount] =
      &buffers.Acquire(Resources::kCandidateCount, kCandidateCountWords_ * word_bytes);
  resources->slots[Resources::kCandidates] = &buffers.Acquire(
      Resources::kCandidates, kMaxCandidateCount_ * sizeof(GpuScaleSpaceCandidate));
  resources->slots[Resources::kKeypoints] =
      &buffers.Acquire(Resources::kKeypoints, max_keypoint_count * sizeof(GpuKeypoint));
  resources->slots[Resources::kFeatures] = &buffers.Acquire(
      Resources::kFeatures,
      max_keypoint_count * ImageFeatureKernels::kFeaturesPerKeypoint_ * sizeof(GpuFeature));
  resources->slots[Resources::kOrientations] = &buffers.Acquire(
      Resources::kOrientations,
      max_keypoint_count * ImageFeatureKernels::kFeaturesPerKeypoint_ * float_bytes);
  resources->slots[Resources::kDescriptorBins] = &buffers.Acquire(
      Resources::kDescriptorBins, max_keypoint_count * ImageFeatureKernels::kFeaturesPerKeypoint_ *
                                      domain::sfm::ImageFeatures::kDescriptorSize_ * float_bytes);
  for (std::size_t octave = 0; octave < layout.octaves().size(); ++octave) {
    resources->slots[Resources::kFirstOctave + octave] =
        &buffers.Acquire(Resources::kFirstOctave + octave,
                         layout.octaves()[octave].PixelCount() *
                             ScaleSpaceLayoutCalculator::kLevelCount_ * float_bytes);
  }
}

void ImageFeatureExtractorWithVulkan::DetectCandidates(vulkan::VulkanDevice& device,
                                                       const domain::frame::RgbImage& image,
                                                       const ScaleSpaceLayout& layout,
                                                       Resources* resources) {
  const std::vector<float> gray = CalculateGrayImage(image);
  const std::uint32_t no_candidates[kCandidateCountWords_] = {};
  vulkan::VulkanComputeRecording recording(device, resources->frames, resources->uploads);
  recording.Upload(*resources->slots[Resources::kGrayImage], gray.data(),
                   gray.size() * sizeof(float));
  recording.Upload(*resources->slots[Resources::kBlurWeights], layout.blur_weights().data(),
                   layout.blur_weights().size() * sizeof(float));
  recording.Upload(*resources->slots[Resources::kCandidateCount], no_candidates,
                   sizeof(no_candidates));
  for (std::size_t octave_index = 0; octave_index < layout.octaves().size(); ++octave_index) {
    RecordFirstLevel(layout, octave_index, image, &recording, resources);
    for (std::uint32_t level = 1; level < ScaleSpaceLayoutCalculator::kLevelCount_; ++level) {
      RecordBlur(layout, octave_index, level - 1, level, level, &recording, resources);
    }
    RecordDetection(layout.octaves()[octave_index], octave_index, &recording, resources);
  }
  recording.MakeHostReadable(*resources->slots[Resources::kCandidateCount]);
  recording.MakeHostReadable(*resources->slots[Resources::kCandidates]);
  recording.SubmitAndWait();
}

std::vector<float> ImageFeatureExtractorWithVulkan::CalculateGrayImage(
    const domain::frame::RgbImage& image) {
  std::vector<float> gray = core::geometry::GrayImageCalculator::Run(image);
  for (auto& value : gray) {
    value /= domain::frame::RgbImage::kMaxCodeValue_;
  }
  return gray;
}

void ImageFeatureExtractorWithVulkan::RecordFirstLevel(const ScaleSpaceLayout& layout,
                                                       std::size_t octave_index,
                                                       const domain::frame::RgbImage& image,
                                                       vulkan::VulkanComputeRecording* recording,
                                                       Resources* resources) {
  using Access = vulkan::VulkanResourceAccess;
  const ScaleSpaceOctave& octave = layout.octaves()[octave_index];
  VulkanScaleSpaceConstants constants = CalculateOctaveConstants(octave);
  const std::uint32_t group_count_x = vulkan::VulkanComputePipeline::GroupCount(
      octave.width(), ImageFeatureKernels::kImageWorkgroupSize_);
  const std::uint32_t group_count_y = vulkan::VulkanComputePipeline::GroupCount(
      octave.height(), ImageFeatureKernels::kImageWorkgroupSize_);
  vulkan::VulkanBuffer* levels = resources->slots[Resources::kFirstOctave + octave_index];
  if (octave_index == 0) {
    constants.source_width = static_cast<std::uint32_t>(image.width());
    constants.source_height = static_cast<std::uint32_t>(image.height());
    recording->Dispatch(resources->upsample,
                        {{resources->slots[Resources::kGrayImage], Access::kComputeRead},
                         {levels, Access::kComputeWrite}},
                        &constants, sizeof(constants), group_count_x, group_count_y);
    RecordBlur(layout, octave_index, 0, 0, 0, recording, resources);
    return;
  }
  const ScaleSpaceOctave& previous = layout.octaves()[octave_index - 1];
  constants.source_width = previous.width();
  constants.source_height = previous.height();
  constants.source_level = ScaleSpaceLayoutCalculator::kNextOctaveLevel_;
  recording->Dispatch(
      resources->downsample,
      {{resources->slots[Resources::kFirstOctave + octave_index - 1], Access::kComputeRead},
       {levels, Access::kComputeWrite}},
      &constants, sizeof(constants), group_count_x, group_count_y);
}

void ImageFeatureExtractorWithVulkan::RecordBlur(
    const ScaleSpaceLayout& layout, std::size_t octave_index, std::uint32_t source_level,
    std::uint32_t destination_level, std::uint32_t blur_row,
    vulkan::VulkanComputeRecording* recording, Resources* resources) {
  using Access = vulkan::VulkanResourceAccess;
  const ScaleSpaceOctave& octave = layout.octaves()[octave_index];
  const std::uint32_t group_count_x = vulkan::VulkanComputePipeline::GroupCount(
      octave.width(), ImageFeatureKernels::kImageWorkgroupSize_);
  const std::uint32_t group_count_y = vulkan::VulkanComputePipeline::GroupCount(
      octave.height(), ImageFeatureKernels::kImageWorkgroupSize_);
  vulkan::VulkanBuffer* levels = resources->slots[Resources::kFirstOctave + octave_index];
  vulkan::VulkanBuffer* scratch = resources->slots[Resources::kBlurScratch];
  vulkan::VulkanBuffer* weights = resources->slots[Resources::kBlurWeights];
  VulkanScaleSpaceConstants constants = CalculateOctaveConstants(octave);
  constants.weight_row = blur_row;
  constants.radius = layout.blur_radii()[blur_row];
  constants.source_level = source_level;
  recording->Dispatch(resources->blur_rows,
                      {{levels, Access::kComputeRead},
                       {scratch, Access::kComputeWrite},
                       {weights, Access::kComputeRead}},
                      &constants, sizeof(constants), group_count_x, group_count_y);
  constants.source_level = 0;
  constants.destination_level = destination_level;
  recording->Dispatch(resources->blur_columns,
                      {{scratch, Access::kComputeRead},
                       {levels, Access::kComputeWrite},
                       {weights, Access::kComputeRead}},
                      &constants, sizeof(constants), group_count_x, group_count_y);
}

void ImageFeatureExtractorWithVulkan::RecordDetection(const ScaleSpaceOctave& octave,
                                                      std::size_t octave_index,
                                                      vulkan::VulkanComputeRecording* recording,
                                                      Resources* resources) {
  using Access = vulkan::VulkanResourceAccess;
  VulkanScaleSpaceConstants constants = CalculateOctaveConstants(octave);
  constants.item_count = static_cast<std::uint32_t>(kMaxCandidateCount_);
  constants.peak_threshold = kPeakThreshold_;
  constants.edge_threshold = kEdgeThreshold_;
  recording->Dispatch(
      resources->detect,
      {{resources->slots[Resources::kFirstOctave + octave_index], Access::kComputeRead},
       {resources->slots[Resources::kCandidateCount], Access::kComputeReadWrite},
       {resources->slots[Resources::kCandidates], Access::kComputeWrite}},
      &constants, sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(octave.width(),
                                                ImageFeatureKernels::kImageWorkgroupSize_),
      vulkan::VulkanComputePipeline::GroupCount(octave.height(),
                                                ImageFeatureKernels::kImageWorkgroupSize_),
      ScaleSpaceLayoutCalculator::kDetectionLevelCount_);
}

std::vector<ImageFeatureExtractorWithVulkan::Keypoint>
ImageFeatureExtractorWithVulkan::ReadCandidates(const ScaleSpaceLayout& layout,
                                                const Resources& resources) {
  std::uint32_t written_count = 0;
  resources.slots[Resources::kCandidateCount]->Read(&written_count, sizeof(written_count));
  const std::size_t candidate_count = std::min<std::size_t>(written_count, kMaxCandidateCount_);
  std::vector<GpuScaleSpaceCandidate> records(candidate_count);
  resources.slots[Resources::kCandidates]->Read(records.data(),
                                                records.size() * sizeof(GpuScaleSpaceCandidate));
  std::vector<Keypoint> candidates(candidate_count);
  for (std::size_t candidate = 0; candidate < candidate_count; ++candidate) {
    const GpuScaleSpaceCandidate& record = records[candidate];
    Keypoint& keypoint = candidates[candidate];
    keypoint.octave_index = static_cast<std::size_t>(static_cast<int>(record.octave) -
                                                     layout.octaves().front().octave());
    keypoint.scale_index = record.scale;
    keypoint.column = record.column;
    keypoint.row = record.row;
    keypoint.x = record.x;
    keypoint.y = record.y;
    keypoint.scale = record.refined_scale;
    keypoint.response = record.response;
  }
  return candidates;
}

std::vector<ImageFeatureExtractorWithVulkan::Keypoint>
ImageFeatureExtractorWithVulkan::SelectKeypoints(std::vector<Keypoint> candidates,
                                                 std::size_t max_keypoint_count) {
  if (candidates.size() > max_keypoint_count) {
    std::sort(candidates.begin(), candidates.end(), IsCoarserOrStronger);
    candidates.resize(max_keypoint_count);
  }
  std::sort(candidates.begin(), candidates.end(), IsBefore);
  return candidates;
}

bool ImageFeatureExtractorWithVulkan::IsCoarserOrStronger(const Keypoint& first,
                                                          const Keypoint& second) {
  return std::make_tuple(second.octave_index, second.scale_index, second.response, first.row,
                         first.column, first.x, first.y, first.scale) <
         std::make_tuple(first.octave_index, first.scale_index, first.response, second.row,
                         second.column, second.x, second.y, second.scale);
}

bool ImageFeatureExtractorWithVulkan::IsBefore(const Keypoint& first, const Keypoint& second) {
  return std::make_tuple(first.octave_index, first.scale_index, first.row, first.column, first.x,
                         first.y, first.scale) <
         std::make_tuple(second.octave_index, second.scale_index, second.row, second.column,
                         second.x, second.y, second.scale);
}

void ImageFeatureExtractorWithVulkan::DescribeKeypoints(vulkan::VulkanDevice& device,
                                                        const ScaleSpaceLayout& layout,
                                                        const std::vector<Keypoint>& keypoints,
                                                        Resources* resources) {
  const std::vector<GpuKeypoint> records = CalculateKeypointRecords(keypoints);
  vulkan::VulkanComputeRecording recording(device, resources->frames, resources->uploads);
  recording.Upload(*resources->slots[Resources::kKeypoints], records.data(),
                   records.size() * sizeof(GpuKeypoint));
  std::size_t first = 0;
  while (first < keypoints.size()) {
    const std::size_t octave_index = keypoints[first].octave_index;
    std::size_t end = first;
    while (end < keypoints.size() && keypoints[end].octave_index == octave_index) {
      ++end;
    }
    RecordOctaveDescription(layout.octaves()[octave_index], octave_index, first, end, &recording,
                            resources);
    first = end;
  }
  RecordEncoding(keypoints.size(), &recording, resources);
  recording.MakeHostReadable(*resources->slots[Resources::kFeatures]);
  recording.SubmitAndWait();
}

std::vector<GpuKeypoint> ImageFeatureExtractorWithVulkan::CalculateKeypointRecords(
    const std::vector<Keypoint>& keypoints) {
  std::vector<GpuKeypoint> records(keypoints.size());
  for (std::size_t index = 0; index < keypoints.size(); ++index) {
    records[index].x = keypoints[index].x;
    records[index].y = keypoints[index].y;
    records[index].sigma = ScaleSpaceLayoutCalculator::CalculateSigma(keypoints[index].scale);
    records[index].level = keypoints[index].scale_index - ScaleSpaceLayoutCalculator::kFirstScale_;
  }
  return records;
}

void ImageFeatureExtractorWithVulkan::RecordOctaveDescription(
    const ScaleSpaceOctave& octave, std::size_t octave_index, std::size_t first, std::size_t end,
    vulkan::VulkanComputeRecording* recording, Resources* resources) {
  using Access = vulkan::VulkanResourceAccess;
  VulkanScaleSpaceConstants constants = CalculateOctaveConstants(octave);
  constants.item_offset = static_cast<std::uint32_t>(first);
  constants.item_count = static_cast<std::uint32_t>(end - first);
  recording->Dispatch(
      resources->orient,
      {{resources->slots[Resources::kFirstOctave + octave_index], Access::kComputeRead},
       {resources->slots[Resources::kKeypoints], Access::kComputeRead},
       {resources->slots[Resources::kOrientations], Access::kComputeWrite}},
      &constants, sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(end - first,
                                                ImageFeatureKernels::kKeypointWorkgroupSize_));
  constants.item_count *=
      ImageFeatureKernels::kFeaturesPerKeypoint_ * ImageFeatureKernels::kDescriptorCellCount_;
  recording->Dispatch(
      resources->accumulate,
      {{resources->slots[Resources::kFirstOctave + octave_index], Access::kComputeRead},
       {resources->slots[Resources::kKeypoints], Access::kComputeRead},
       {resources->slots[Resources::kOrientations], Access::kComputeRead},
       {resources->slots[Resources::kDescriptorBins], Access::kComputeWrite}},
      &constants, sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(constants.item_count,
                                                ImageFeatureKernels::kKeypointWorkgroupSize_));
}

void ImageFeatureExtractorWithVulkan::RecordEncoding(std::size_t keypoint_count,
                                                     vulkan::VulkanComputeRecording* recording,
                                                     Resources* resources) {
  using Access = vulkan::VulkanResourceAccess;
  VulkanScaleSpaceConstants constants;
  constants.item_count =
      static_cast<std::uint32_t>(keypoint_count * ImageFeatureKernels::kFeaturesPerKeypoint_);
  recording->Dispatch(resources->encode,
                      {{resources->slots[Resources::kFeatures], Access::kComputeWrite},
                       {resources->slots[Resources::kOrientations], Access::kComputeRead},
                       {resources->slots[Resources::kDescriptorBins], Access::kComputeRead}},
                      &constants, sizeof(constants),
                      vulkan::VulkanComputePipeline::GroupCount(
                          constants.item_count, ImageFeatureKernels::kKeypointWorkgroupSize_));
}

domain::sfm::ImageFeatures ImageFeatureExtractorWithVulkan::ReadFeatures(
    const ScaleSpaceLayout& layout, const std::vector<Keypoint>& keypoints,
    const Resources& resources) {
  const std::size_t slot_count = keypoints.size() * ImageFeatureKernels::kFeaturesPerKeypoint_;
  std::vector<GpuFeature> records(slot_count);
  resources.slots[Resources::kFeatures]->Read(records.data(), records.size() * sizeof(GpuFeature));
  std::size_t feature_count = 0;
  for (const auto& record : records) {
    feature_count += record.is_valid != 0 ? 1 : 0;
  }
  domain::sfm::ImageFeatures features;
  features.keypoints().resize(static_cast<Eigen::Index>(feature_count), Eigen::NoChange);
  features.descriptors().resize(static_cast<Eigen::Index>(feature_count),
                                domain::sfm::ImageFeatures::kDescriptorSize_);
  Eigen::Index feature = 0;
  for (std::size_t slot = 0; slot < slot_count; ++slot) {
    const GpuFeature& record = records[slot];
    if (record.is_valid == 0) {
      continue;
    }
    const Keypoint& keypoint = keypoints[slot / ImageFeatureKernels::kFeaturesPerKeypoint_];
    const float pixel_step = layout.octaves()[keypoint.octave_index].PixelStep();
    features.keypoints().row(feature) = Eigen::RowVector4f(
        keypoint.x * pixel_step + kPixelCenter_, keypoint.y * pixel_step + kPixelCenter_,
        ScaleSpaceLayoutCalculator::CalculateSigma(keypoint.scale) * pixel_step,
        record.orientation);
    std::memcpy(features.descriptors().row(feature).data(), record.descriptor_words,
                static_cast<std::size_t>(domain::sfm::ImageFeatures::kDescriptorSize_));
    ++feature;
  }
  return features;
}

VulkanScaleSpaceConstants ImageFeatureExtractorWithVulkan::CalculateOctaveConstants(
    const ScaleSpaceOctave& octave) {
  VulkanScaleSpaceConstants constants;
  constants.width = octave.width();
  constants.height = octave.height();
  constants.source_width = octave.width();
  constants.source_height = octave.height();
  constants.octave = octave.octave();
  return constants;
}

}  // namespace phase::infrastructure::sfm
