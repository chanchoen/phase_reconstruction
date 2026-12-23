#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEVICE_FRAME_READER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEVICE_FRAME_READER_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "infrastructure/splat/preparation/splat_gpu_types.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {

class SplatDeviceFrameReaderWithVulkan {
 public:
  explicit SplatDeviceFrameReaderWithVulkan(vulkan::VulkanDevice& device);
  SplatDeviceFrameReaderWithVulkan(const SplatDeviceFrameReaderWithVulkan&) = delete;
  SplatDeviceFrameReaderWithVulkan& operator=(const SplatDeviceFrameReaderWithVulkan&) = delete;

  SplatCompositingInput ReadInput(SplatPreparationResourcesWithVulkan& resources,
                                  const VulkanSplatDeviceFrame& frame) const;
  SplatTileLists ReadTileLists(SplatPreparationResourcesWithVulkan& resources,
                               const VulkanSplatDeviceFrame& frame) const;
  std::vector<std::int32_t> ReadTileOffsets(SplatPreparationResourcesWithVulkan& resources,
                                            const VulkanSplatDeviceFrame& frame) const;
  std::vector<float> ReadSortedDepths(SplatPreparationResourcesWithVulkan& resources,
                                      const VulkanSplatDeviceFrame& frame) const;

 private:
  static std::size_t CalculateTileCount(const VulkanSplatDeviceFrame& frame);

  template <typename Value>
  std::vector<Value> ReadValues(SplatPreparationResourcesWithVulkan& resources,
                                const vulkan::VulkanBuffer& source, std::size_t count) const {
    const std::vector<std::uint8_t> bytes = ReadBack(resources, source, count * sizeof(Value));
    std::vector<Value> values(count);
    std::memcpy(values.data(), bytes.data(), bytes.size());
    return values;
  }

  std::vector<std::uint8_t> ReadBack(SplatPreparationResourcesWithVulkan& resources,
                                     const vulkan::VulkanBuffer& source,
                                     std::size_t byte_count) const;

  vulkan::VulkanDevice& device_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEVICE_FRAME_READER_WITH_VULKAN_H_
