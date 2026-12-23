#include "infrastructure/splat/preparation/splat_device_frame_reader_with_vulkan.h"

#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"

namespace phase::infrastructure::splat {

SplatCompositingInput SplatDeviceFrameReaderWithVulkan::ReadInput(
    SplatPreparationResourcesWithVulkan& resources, const VulkanSplatDeviceFrame& frame) const {
  const std::size_t count = static_cast<std::size_t>(frame.splat_count());
  SplatCompositingInput input;
  if (count == 0) {
    return input;
  }
  input.sorted_splats = ReadValues<GpuSplat>(resources, *frame.sorted_splats(), count);
  input.gaussian_indices = ReadValues<std::int32_t>(resources, *frame.sorted_indices(), count);
  input.opacity_compensations = ReadValues<float>(resources, *frame.sorted_compensations(), count);
  return input;
}

SplatTileLists SplatDeviceFrameReaderWithVulkan::ReadTileLists(
    SplatPreparationResourcesWithVulkan& resources, const VulkanSplatDeviceFrame& frame) const {
  SplatTileLists lists;
  lists.tile_size = frame.tile_size();
  lists.tile_count_x = frame.tile_count_x();
  lists.tile_count_y = frame.tile_count_y();
  if (frame.tile_offsets() == nullptr) {
    return lists;
  }
  const std::size_t entry_count = static_cast<std::size_t>(frame.tile_entry_count());
  lists.tile_offsets = ReadTileOffsets(resources, frame);
  if (entry_count > 0) {
    lists.tile_splats = ReadValues<std::int32_t>(resources, *frame.tile_splats(), entry_count);
  }
  return lists;
}

std::vector<std::int32_t> SplatDeviceFrameReaderWithVulkan::ReadTileOffsets(
    SplatPreparationResourcesWithVulkan& resources, const VulkanSplatDeviceFrame& frame) const {
  if (frame.tile_offsets() == nullptr) {
    return {};
  }
  return ReadValues<std::int32_t>(resources, *frame.tile_offsets(), CalculateTileCount(frame) + 1);
}

std::vector<float> SplatDeviceFrameReaderWithVulkan::ReadSortedDepths(
    SplatPreparationResourcesWithVulkan& resources, const VulkanSplatDeviceFrame& frame) const {
  if (frame.splat_count() == 0) {
    return {};
  }
  return ReadValues<float>(resources, *frame.sorted_depths(),
                           static_cast<std::size_t>(frame.splat_count()));
}

std::size_t SplatDeviceFrameReaderWithVulkan::CalculateTileCount(
    const VulkanSplatDeviceFrame& frame) {
  return static_cast<std::size_t>(frame.tile_count_x()) *
         static_cast<std::size_t>(frame.tile_count_y());
}

std::vector<std::uint8_t> SplatDeviceFrameReaderWithVulkan::ReadBack(
    SplatPreparationResourcesWithVulkan& resources, const vulkan::VulkanBuffer& source,
    std::size_t byte_count) const {
  std::vector<std::uint8_t> bytes(byte_count);
  if (byte_count == 0) {
    return bytes;
  }
  vulkan::VulkanBuffer& readback =
      resources.Buffer(SplatPreparationResourcesWithVulkan::kReadback, byte_count);
  vulkan::VulkanComputeRecording recording(device_, resources.frames(), resources.uploads());
  recording.Copy(source, readback, byte_count);
  recording.MakeHostReadable(readback);
  recording.SubmitAndWait();
  readback.Read(bytes.data(), byte_count);
  return bytes;
}

SplatDeviceFrameReaderWithVulkan::SplatDeviceFrameReaderWithVulkan(vulkan::VulkanDevice& device)
    : device_(device) {}

}  // namespace phase::infrastructure::splat
