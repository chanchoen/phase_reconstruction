#include "infrastructure/sfm/vulkan/image_feature_matcher_with_vulkan.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "infrastructure/sfm/vulkan/image_feature_gpu_types.h"
#include "infrastructure/sfm/vulkan/image_feature_kernels.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"

namespace phase::infrastructure::sfm {

struct ImageFeatureMatcherWithVulkan::Resources {
  enum Slot : std::size_t {
    kDescriptors,
    kQueryTiles,
    kReverseRows,
    kTargetPartials,
    kMatches,
    kSlotCount
  };

  static constexpr std::uint32_t kDescriptorBinding_ = PHASE_SFM_DESCRIPTOR_BINDING;
  static constexpr std::uint32_t kQueryTileBinding_ = PHASE_SFM_QUERY_TILE_BINDING;
  static constexpr std::uint32_t kMatchBinding_ = PHASE_SFM_MATCH_BINDING;
  static constexpr std::uint32_t kTargetPartialBinding_ = PHASE_SFM_TARGET_PARTIAL_BINDING;
  static constexpr std::uint32_t kReverseRowsBinding_ = PHASE_SFM_REVERSE_ROWS_BINDING;

  static std::vector<vulkan::VulkanBufferPoolSlot> Slots() {
    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    const VkBufferUsageFlags resident =
        storage | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    std::vector<vulkan::VulkanBufferPoolSlot> slots(
        kSlotCount, {resident, vulkan::VulkanMemoryKind::kDeviceLocal});
    slots[kMatches] = {storage, vulkan::VulkanMemoryKind::kHostReadback};
    return slots;
  }

  explicit Resources(vulkan::VulkanDevice& device)
      : match(device,
              {"sfm_match_descriptors",
               ImageFeatureKernels::MatchDescriptors(),
               {kDescriptorBinding_, kQueryTileBinding_, kMatchBinding_, kTargetPartialBinding_},
               sizeof(VulkanDescriptorMatchingConstants)}),
        match_reverse(device, {"sfm_match_reverse_descriptors",
                               ImageFeatureKernels::MatchReverseDescriptors(),
                               {kMatchBinding_, kTargetPartialBinding_, kReverseRowsBinding_},
                               sizeof(VulkanDescriptorMatchingConstants)}),
        buffers(device.allocator(), Slots(), "image feature matching"),
        frames(device.queue(), 1),
        uploads(device.allocator(), vulkan::VulkanMemoryKind::kHostUpload) {}

  vulkan::VulkanComputeKernel match;
  vulkan::VulkanComputeKernel match_reverse;
  vulkan::VulkanBufferPool buffers;
  vulkan::VulkanFrameRing frames;
  vulkan::VulkanStagingRing uploads;
  vulkan::VulkanBuffer* slots[kSlotCount] = {};
};

ImageFeatureMatcherWithVulkan::ImageFeatureMatcherWithVulkan(
    std::shared_ptr<StructureFromMotionDevice> device)
    : device_(std::move(device)) {
  if (device_ == nullptr) {
    throw std::invalid_argument("The feature matcher needs a structure from motion device.");
  }
}

std::vector<domain::sfm::ViewGraphPair> ImageFeatureMatcherWithVulkan::Run(
    const std::vector<domain::sfm::ImageFeatures>& features,
    const std::vector<domain::sfm::ViewGraphPair>& pairs,
    std::shared_ptr<core::ports::ProgressReporter> progress_reporter, std::stop_token stop_token) {
  ValidatePairs(features, pairs);
  std::vector<domain::sfm::ViewGraphPair> matched = pairs;
  const std::vector<std::uint32_t> feature_offsets = CalculateFeatureOffsets(features);
  progress_reporter->Report(0.0f);
  if (pairs.empty() || feature_offsets.back() == 0) {
    progress_reporter->Report(1.0f);
    return matched;
  }
  const std::shared_ptr<vulkan::VulkanDevice> device = device_->Acquire();
  Resources resources(*device);
  UploadDescriptors(*device, features, feature_offsets, &resources);
  std::size_t first_pair = 0;
  while (first_pair < pairs.size() && !stop_token.stop_requested()) {
    const Batch batch = CalculateBatch(feature_offsets, pairs, first_pair);
    if (batch.row_count > 0) {
      CollectMatches(batch, MatchBatch(*device, batch, &resources), &matched);
    }
    first_pair = batch.end_pair;
    progress_reporter->ReportSteps(first_pair, pairs.size());
  }
  resources.frames.WaitAll();
  return matched;
}

void ImageFeatureMatcherWithVulkan::ValidatePairs(
    const std::vector<domain::sfm::ImageFeatures>& features,
    const std::vector<domain::sfm::ViewGraphPair>& pairs) {
  for (const auto& image_features : features) {
    if (!image_features.IsValid()) {
      throw std::invalid_argument("An image has descriptors that do not match its keypoints.");
    }
  }
  for (const auto& pair : pairs) {
    if (pair.first_image() >= features.size() || pair.second_image() >= features.size() ||
        pair.first_image() == pair.second_image()) {
      throw std::invalid_argument("An image pair names an image outside the feature list.");
    }
  }
}

std::vector<std::uint32_t> ImageFeatureMatcherWithVulkan::CalculateFeatureOffsets(
    const std::vector<domain::sfm::ImageFeatures>& features) {
  std::vector<std::uint32_t> feature_offsets(features.size() + 1, 0);
  for (std::size_t image = 0; image < features.size(); ++image) {
    feature_offsets[image + 1] =
        feature_offsets[image] + static_cast<std::uint32_t>(features[image].FeatureCount());
  }
  return feature_offsets;
}

void ImageFeatureMatcherWithVulkan::UploadDescriptors(
    vulkan::VulkanDevice& device, const std::vector<domain::sfm::ImageFeatures>& features,
    const std::vector<std::uint32_t>& feature_offsets, Resources* resources) {
  const std::size_t descriptor_bytes =
      static_cast<std::size_t>(domain::sfm::ImageFeatures::kDescriptorSize_);
  vulkan::VulkanBuffer& descriptors = resources->buffers.Acquire(
      Resources::kDescriptors, feature_offsets.back() * descriptor_bytes);
  resources->slots[Resources::kDescriptors] = &descriptors;
  std::size_t image = 0;
  while (image < features.size()) {
    vulkan::VulkanComputeRecording recording(device, resources->frames, resources->uploads);
    std::size_t uploaded_bytes = 0;
    while (image < features.size() && uploaded_bytes < kMaxUploadBytesPerSubmission_) {
      const std::size_t byte_count = features[image].FeatureCount() * descriptor_bytes;
      recording.Upload(descriptors, features[image].descriptors().data(), byte_count,
                       feature_offsets[image] * descriptor_bytes);
      uploaded_bytes += byte_count;
      ++image;
    }
    recording.SubmitAndWait();
  }
}

ImageFeatureMatcherWithVulkan::Batch ImageFeatureMatcherWithVulkan::CalculateBatch(
    const std::vector<std::uint32_t>& feature_offsets,
    const std::vector<domain::sfm::ViewGraphPair>& pairs, std::size_t first_pair) {
  Batch batch;
  batch.first_pair = first_pair;
  batch.end_pair = first_pair;
  std::uint64_t comparison_count = 0;
  while (batch.end_pair < pairs.size()) {
    const domain::sfm::ViewGraphPair& pair = pairs[batch.end_pair];
    const std::uint64_t first_count =
        feature_offsets[pair.first_image() + 1] - feature_offsets[pair.first_image()];
    const std::uint64_t second_count =
        feature_offsets[pair.second_image() + 1] - feature_offsets[pair.second_image()];
    const std::uint64_t pair_comparisons = first_count * second_count;
    const std::uint64_t pair_rows = first_count + second_count;
    const std::uint64_t pair_tiles = CalculateTileCount(first_count);
    const std::uint64_t pair_partials = pair_tiles * second_count;
    if (batch.end_pair > first_pair &&
        (comparison_count + pair_comparisons > kMaxComparisonsPerDispatch_ ||
         batch.row_count + pair_rows > kMaxRowsPerDispatch_ ||
         batch.query_tiles.size() + pair_tiles > kMaxTilesPerDispatch_ ||
         (batch.partial_count + pair_partials) * sizeof(GpuTargetPartial) >
             kMaxPartialBytesPerDispatch_)) {
      break;
    }
    AppendPair(feature_offsets, pair.first_image(), pair.second_image(), &batch);
    comparison_count += pair_comparisons;
    ++batch.end_pair;
  }
  batch.directed_pair_rows.push_back(batch.row_count);
  return batch;
}

std::uint64_t ImageFeatureMatcherWithVulkan::CalculateTileCount(std::uint64_t query_count) {
  return (query_count + ImageFeatureKernels::kMatchQueryTileSize_ - 1) /
         ImageFeatureKernels::kMatchQueryTileSize_;
}

void ImageFeatureMatcherWithVulkan::AppendPair(const std::vector<std::uint32_t>& feature_offsets,
                                               std::size_t query_image, std::size_t target_image,
                                               Batch* batch) {
  const std::uint32_t query_count = feature_offsets[query_image + 1] - feature_offsets[query_image];
  const std::uint32_t target_count =
      feature_offsets[target_image + 1] - feature_offsets[target_image];
  const std::uint32_t tile_count = static_cast<std::uint32_t>(CalculateTileCount(query_count));
  const std::uint32_t forward_row = batch->row_count;
  const std::uint32_t reverse_row = forward_row + query_count;
  const std::uint32_t partial_offset = static_cast<std::uint32_t>(batch->partial_count);
  batch->directed_pair_rows.push_back(forward_row);
  batch->directed_pair_rows.push_back(reverse_row);
  for (std::uint32_t tile = 0; tile < tile_count; ++tile) {
    const std::uint32_t first_query = tile * ImageFeatureKernels::kMatchQueryTileSize_;
    GpuQueryTile query_tile;
    query_tile.first_row = forward_row + first_query;
    query_tile.query_feature = feature_offsets[query_image] + first_query;
    query_tile.query_count =
        std::min(ImageFeatureKernels::kMatchQueryTileSize_, query_count - first_query);
    query_tile.first_query = first_query;
    query_tile.target_feature = feature_offsets[target_image];
    query_tile.target_count = target_count;
    query_tile.partial_offset = partial_offset + tile * target_count;
    batch->query_tiles.push_back(query_tile);
  }
  if (target_count > 0) {
    GpuReverseRows rows;
    rows.first_reverse_row = batch->reverse_row_count;
    rows.first_row = reverse_row;
    rows.partial_offset = partial_offset;
    rows.tile_count = tile_count;
    rows.row_count = target_count;
    batch->reverse_rows.push_back(rows);
    batch->reverse_row_count += target_count;
  }
  batch->partial_count += static_cast<std::uint64_t>(tile_count) * target_count;
  batch->row_count += query_count + target_count;
}

std::vector<std::uint32_t> ImageFeatureMatcherWithVulkan::MatchBatch(vulkan::VulkanDevice& device,
                                                                     const Batch& batch,
                                                                     Resources* resources) {
  using Access = vulkan::VulkanResourceAccess;
  const std::size_t word_bytes = sizeof(std::uint32_t);
  const std::size_t query_tile_bytes = batch.query_tiles.size() * sizeof(GpuQueryTile);
  const std::size_t reverse_rows_bytes = batch.reverse_rows.size() * sizeof(GpuReverseRows);
  const std::size_t partial_bytes =
      static_cast<std::size_t>(batch.partial_count) * sizeof(GpuTargetPartial);
  vulkan::VulkanBuffer& query_tiles =
      resources->buffers.Acquire(Resources::kQueryTiles, std::max(query_tile_bytes, word_bytes));
  vulkan::VulkanBuffer& reverse_rows =
      resources->buffers.Acquire(Resources::kReverseRows, std::max(reverse_rows_bytes, word_bytes));
  vulkan::VulkanBuffer& partials =
      resources->buffers.Acquire(Resources::kTargetPartials, std::max(partial_bytes, word_bytes));
  vulkan::VulkanBuffer& matches =
      resources->buffers.Acquire(Resources::kMatches, batch.row_count * word_bytes);
  VulkanDescriptorMatchingConstants constants;
  constants.row_count = batch.row_count;
  constants.max_distance = kMaxDistance_;
  constants.max_distance_ratio = kMaxDistanceRatio_;
  vulkan::VulkanComputeRecording recording(device, resources->frames, resources->uploads);
  if (!batch.query_tiles.empty()) {
    constants.item_count = static_cast<std::uint32_t>(batch.query_tiles.size());
    recording.Upload(query_tiles, batch.query_tiles.data(), query_tile_bytes);
    recording.Dispatch(resources->match,
                       {{resources->slots[Resources::kDescriptors], Access::kComputeRead},
                        {&query_tiles, Access::kComputeRead},
                        {&matches, Access::kComputeWrite},
                        {&partials, Access::kComputeWrite}},
                       &constants, sizeof(constants),
                       static_cast<std::uint32_t>(batch.query_tiles.size()));
  }
  if (!batch.reverse_rows.empty()) {
    constants.item_count = static_cast<std::uint32_t>(batch.reverse_rows.size());
    constants.row_count = batch.reverse_row_count;
    recording.Upload(reverse_rows, batch.reverse_rows.data(), reverse_rows_bytes);
    recording.Dispatch(resources->match_reverse,
                       {{&matches, Access::kComputeWrite},
                        {&partials, Access::kComputeRead},
                        {&reverse_rows, Access::kComputeRead}},
                       &constants, sizeof(constants),
                       vulkan::VulkanComputePipeline::GroupCount(
                           batch.reverse_row_count, ImageFeatureKernels::kKeypointWorkgroupSize_));
  }
  recording.MakeHostReadable(matches);
  recording.SubmitAndWait();
  std::vector<std::uint32_t> rows(batch.row_count);
  matches.Read(rows.data(), rows.size() * word_bytes);
  return rows;
}

void ImageFeatureMatcherWithVulkan::CollectMatches(const Batch& batch,
                                                   const std::vector<std::uint32_t>& rows,
                                                   std::vector<domain::sfm::ViewGraphPair>* pairs) {
  for (std::size_t pair = batch.first_pair; pair < batch.end_pair; ++pair) {
    const std::size_t forward = 2 * (pair - batch.first_pair);
    const std::uint32_t forward_start = batch.directed_pair_rows[forward];
    const std::uint32_t backward_start = batch.directed_pair_rows[forward + 1];
    const std::uint32_t backward_end = batch.directed_pair_rows[forward + 2];
    const std::uint32_t first_count = backward_start - forward_start;
    const std::uint32_t second_count = backward_end - backward_start;
    std::vector<std::uint32_t> mutual;
    for (std::uint32_t first = 0; first < first_count; ++first) {
      const std::uint32_t second = rows[forward_start + first];
      if (second < second_count && rows[backward_start + second] == first) {
        mutual.push_back(first);
        mutual.push_back(second);
      }
    }
    Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& matches = (*pairs)[pair].matches();
    matches.resize(static_cast<Eigen::Index>(mutual.size() / 2), 2);
    for (Eigen::Index match = 0; match < matches.rows(); ++match) {
      matches(match, 0) = mutual[static_cast<std::size_t>(2 * match)];
      matches(match, 1) = mutual[static_cast<std::size_t>(2 * match + 1)];
    }
  }
}

}  // namespace phase::infrastructure::sfm
