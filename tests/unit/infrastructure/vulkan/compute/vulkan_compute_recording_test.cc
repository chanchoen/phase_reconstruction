#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

static VulkanComputeKernelDescription ScanBlocksDescription() {
  VulkanComputeKernelDescription description;
  description.set_name("scan_blocks");
  description.set_spirv(splat::SplatPreparationKernels::ScanBlocks());
  description.set_buffer_bindings({0, 2, 3});
  description.set_push_constant_bytes(sizeof(splat::VulkanScanParameters));
  return description;
}

static VulkanBuffer DeviceBuffer(const VulkanDevice& device, std::size_t byte_count) {
  return VulkanBuffer(device.allocator(), byte_count,
                      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                          VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                      VulkanMemoryKind::kDeviceLocal);
}

static VulkanBuffer ReadbackBuffer(const VulkanDevice& device, std::size_t byte_count) {
  return VulkanBuffer(device.allocator(), byte_count,
                      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                      VulkanMemoryKind::kHostReadback);
}

static std::vector<std::uint32_t> ReadWords(const VulkanBuffer& buffer, std::size_t count) {
  std::vector<std::uint32_t> words(count);
  buffer.Read(words.data(), count * sizeof(std::uint32_t));
  return words;
}

TEST(VulkanComputeRecording, FillsUploadsAndCopiesInRecordingOrder) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  constexpr std::size_t kWordCount = 16;
  constexpr std::size_t kByteCount = kWordCount * sizeof(std::uint32_t);
  VulkanBuffer target = DeviceBuffer(*device, kByteCount);
  const VulkanBuffer readback = ReadbackBuffer(*device, kByteCount);
  VulkanFrameRing frames(device->queue(), 1);
  VulkanStagingRing uploads(device->allocator(), VulkanMemoryKind::kHostUpload);
  VulkanComputeRecording recording(*device, frames, uploads);
  EXPECT_TRUE(recording.is_open());
  recording.Fill(target, 0u, kByteCount);
  recording.Fill(target, 7u, 6);
  recording.Fill(target, 9u, 100, 60);
  const std::vector<std::uint32_t> uploaded = {11, 12, 13};
  recording.Upload(target, uploaded.data(), uploaded.size() * sizeof(std::uint32_t), 16);
  recording.Upload(target, uploaded.data(), 0);
  recording.Copy(target, readback, kByteCount);
  recording.MakeHostReadable(readback);
  recording.SubmitAndWait();
  EXPECT_FALSE(recording.is_open());

  const std::vector<std::uint32_t> words = ReadWords(readback, kWordCount);
  const std::vector<std::uint32_t> expected = {7, 7, 0, 0, 11, 12, 13, 0, 0, 0, 0, 0, 0, 0, 0, 9};
  EXPECT_EQ(words, expected);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanComputeRecording, WritesAnUnusedHostBufferAtOnce) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanBuffer source(device->allocator(), 16,
                      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                      VulkanMemoryKind::kHostUpload);
  ASSERT_TRUE(source.is_host_visible());
  const VulkanBuffer readback = ReadbackBuffer(*device, 16);
  VulkanFrameRing frames(device->queue(), 1);
  VulkanStagingRing uploads(device->allocator(), VulkanMemoryKind::kHostUpload);
  VulkanComputeRecording recording(*device, frames, uploads);
  const std::vector<std::uint32_t> values = {3, 1, 4, 1};
  recording.Upload(source, values.data(), values.size() * sizeof(std::uint32_t));
  EXPECT_EQ(ReadWords(source, values.size()), values);
  recording.Copy(source, readback, 16);
  recording.MakeHostReadable(readback);
  recording.SubmitAndWait();
  EXPECT_EQ(ReadWords(readback, values.size()), values);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanComputeRecording, WritesAnIdleUnifiedDeviceBufferWithoutStaging) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanBuffer target = DeviceBuffer(*device, 16);
  if (!target.is_host_visible()) {
    GTEST_SKIP() << "device buffers are not host visible on this device";
  }
  VulkanFrameRing frames(device->queue(), 1);
  VulkanStagingRing uploads(device->allocator(), VulkanMemoryKind::kHostUpload);
  VulkanComputeRecording recording(*device, frames, uploads);
  const std::vector<std::uint32_t> values = {2, 7, 1, 8};
  recording.Upload(target, values.data(), values.size() * sizeof(std::uint32_t));
  EXPECT_EQ(uploads.allocated_bytes(), 0u);
  const VulkanBuffer readback = ReadbackBuffer(*device, 16);
  const VulkanBuffer& readable = target.is_host_readable() ? target : readback;
  recording.PrepareHostRead(target, readable, 16);
  recording.SubmitAndWait();
  EXPECT_EQ(ReadWords(readable, values.size()), values);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanComputeRecording, PreparingAHostReadOfTheSameBufferSkipsTheCopy) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanBuffer readback = ReadbackBuffer(*device, 16);
  VulkanFrameRing frames(device->queue(), 1);
  VulkanStagingRing uploads(device->allocator(), VulkanMemoryKind::kHostUpload);
  VulkanComputeRecording recording(*device, frames, uploads);
  recording.Fill(readback, 5u, 16);
  recording.PrepareHostRead(readback, readback, 16);
  recording.SubmitAndWait();
  EXPECT_EQ(ReadWords(readback, 4), (std::vector<std::uint32_t>{5, 5, 5, 5}));
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanComputeRecording, DispatchesAKernelOverItsBoundBuffers) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  constexpr std::uint32_t kCount = 1000;
  const VulkanComputeKernel kernel(*device, ScanBlocksDescription());
  VulkanBuffer values(device->allocator(), kCount * sizeof(std::uint32_t),
                      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VulkanMemoryKind::kHostUpload);
  const VulkanBuffer sums = ReadbackBuffer(*device, kCount * sizeof(std::uint32_t));
  std::vector<std::uint32_t> input(kCount);
  for (std::uint32_t index = 0; index < kCount; ++index) {
    input[index] = index + 1;
  }
  VulkanFrameRing frames(device->queue(), 1);
  VulkanStagingRing uploads(device->allocator(), VulkanMemoryKind::kHostUpload);
  VulkanComputeRecording recording(*device, frames, uploads);
  recording.Upload(values, input.data(), input.size() * sizeof(std::uint32_t));
  const splat::VulkanScanParameters parameters{kCount, 0};
  recording.Dispatch(kernel,
                     {{&values, VulkanResourceAccess::kComputeRead},
                      {&values, VulkanResourceAccess::kComputeRead},
                      {&sums, VulkanResourceAccess::kComputeWrite}},
                     &parameters, sizeof(parameters), 1);
  recording.MakeHostReadable(sums);
  recording.SubmitAndWait();

  const std::vector<std::uint32_t> result = ReadWords(sums, kCount);
  for (std::uint32_t index = 0; index < kCount; ++index) {
    ASSERT_EQ(result[index], index * (index + 1) / 2) << index;
  }
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanComputeRecording, RejectsMisuseAndASecondSubmission) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanComputeKernel kernel(*device, ScanBlocksDescription());
  VulkanBuffer buffer = DeviceBuffer(*device, 64);
  const VulkanBuffer other = DeviceBuffer(*device, 64);
  const splat::VulkanScanParameters parameters{16, 0};
  const std::vector<std::uint32_t> data(32, 1u);
  VulkanFrameRing frames(device->queue(), 1);
  VulkanStagingRing uploads(device->allocator(), VulkanMemoryKind::kHostUpload);
  VulkanComputeRecording recording(*device, frames, uploads);
  EXPECT_THROW(recording.Dispatch(kernel,
                                  {{&buffer, VulkanResourceAccess::kComputeRead},
                                   {&other, VulkanResourceAccess::kComputeWrite}},
                                  &parameters, sizeof(parameters), 1),
               std::invalid_argument);
  EXPECT_THROW(recording.Dispatch(kernel,
                                  {{&buffer, VulkanResourceAccess::kComputeRead},
                                   {&buffer, VulkanResourceAccess::kTransferRead},
                                   {&other, VulkanResourceAccess::kComputeWrite}},
                                  &parameters, sizeof(parameters), 1),
               std::invalid_argument);
  EXPECT_THROW(recording.Upload(buffer, data.data(), 64, 8), std::out_of_range);
  EXPECT_THROW(recording.Fill(buffer, 0u, 4, 2), std::out_of_range);
  EXPECT_THROW(recording.Fill(buffer, 0u, 4, 64), std::out_of_range);
  EXPECT_THROW(recording.Copy(buffer, other, 128), std::out_of_range);
  const VulkanBuffer unallocated;
  EXPECT_THROW(recording.MakeHostReadable(unallocated), std::invalid_argument);

  recording.SubmitAndWait();
  EXPECT_FALSE(recording.is_open());
  EXPECT_THROW(recording.Dispatch(kernel,
                                  {{&buffer, VulkanResourceAccess::kComputeRead},
                                   {&buffer, VulkanResourceAccess::kComputeRead},
                                   {&other, VulkanResourceAccess::kComputeWrite}},
                                  &parameters, sizeof(parameters), 1),
               std::logic_error);
  EXPECT_THROW(recording.Submit(), std::logic_error);
  EXPECT_THROW(recording.SubmitAndWait(), std::logic_error);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan
