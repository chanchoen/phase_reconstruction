#ifndef TEST_UNIT_INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_TEST_SUPPORT_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "infrastructure/splat/preparation/splat_device_frame_reader_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat::test_support {
struct PreparationTestValues {
  static constexpr std::size_t kEntryCapacity_ = std::size_t{1} << 22;
};

template <typename Value>
std::vector<Value> ReadPreparationValues(vulkan::VulkanDevice& device,
                                         SplatPreparationResourcesWithVulkan& resources,
                                         const vulkan::VulkanBuffer& source, std::size_t count) {
  std::vector<Value> values(count);
  if (count == 0) {
    return values;
  }
  const std::size_t bytes = count * sizeof(Value);
  vulkan::VulkanBuffer& readback =
      resources.Buffer(SplatPreparationResourcesWithVulkan::kReadback, bytes);
  vulkan::VulkanComputeRecording recording(device, resources.frames(), resources.uploads());
  recording.Copy(source, readback, bytes);
  recording.MakeHostReadable(readback);
  recording.SubmitAndWait();
  readback.Read(values.data(), bytes);
  return values;
}

template <typename Value>
void WritePreparationValues(vulkan::VulkanDevice& device,
                            SplatPreparationResourcesWithVulkan& resources,
                            vulkan::VulkanBuffer& destination, const std::vector<Value>& values) {
  vulkan::VulkanComputeRecording recording(device, resources.frames(), resources.uploads());
  recording.Upload(destination, values.data(), values.size() * sizeof(Value));
  recording.SubmitAndWait();
}

class SplatPreparationReadback {
 public:
  explicit SplatPreparationReadback(vulkan::VulkanDevice& device)
      : resources_(device), reader_(device) {}

  SplatCompositingInput ReadInput(const SplatPreparationPassWithVulkan& pass) {
    return reader_.ReadInput(resources_, pass.device_frame());
  }
  SplatTileLists ReadTileLists(const SplatPreparationPassWithVulkan& pass) {
    return reader_.ReadTileLists(resources_, pass.device_frame());
  }
  std::vector<std::int32_t> ReadTileOffsets(const SplatPreparationPassWithVulkan& pass) {
    return reader_.ReadTileOffsets(resources_, pass.device_frame());
  }
  std::vector<float> ReadSortedDepths(const SplatPreparationPassWithVulkan& pass) {
    return reader_.ReadSortedDepths(resources_, pass.device_frame());
  }

 private:
  SplatPreparationResourcesWithVulkan resources_;
  SplatDeviceFrameReaderWithVulkan reader_;
};

}  // namespace phase::infrastructure::splat::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_TEST_SUPPORT_H_
