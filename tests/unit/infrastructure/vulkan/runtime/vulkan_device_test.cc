#include "infrastructure/vulkan/runtime/vulkan_device.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <random>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "core/io/path/path_text_converter.h"
#include "infrastructure/platform/current_platform.h"
#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/pipeline/vulkan_compute_pipeline.h"
#include "infrastructure/vulkan/pipeline/vulkan_pipeline_layout.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

class RetirementProbe {
 public:
  explicit RetirementProbe(bool* released) : released_(released) {}
  RetirementProbe(RetirementProbe&& other) noexcept
      : released_(std::exchange(other.released_, nullptr)) {}
  RetirementProbe(const RetirementProbe&) = delete;
  RetirementProbe& operator=(const RetirementProbe&) = delete;
  RetirementProbe& operator=(RetirementProbe&&) = delete;
  ~RetirementProbe() {
    if (released_ != nullptr) {
      *released_ = true;
    }
  }

 private:
  bool* released_ = nullptr;
};

static std::string HexText(const std::array<std::uint8_t, 16>& bytes) {
  std::string text;
  for (const std::uint8_t byte : bytes) {
    char digits[3] = {};
    std::snprintf(digits, sizeof(digits), "%02x", static_cast<unsigned int>(byte));
    text += digits;
  }
  return text;
}

static void BuildScanPipeline(const VulkanDevice& device) {
  const VulkanPipelineLayout layout(
      device.handles(), {std::vector<VkDescriptorType>(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
                         VK_SHADER_STAGE_COMPUTE_BIT,
                         sizeof(splat::VulkanScanParameters),
                         {0, 2, 3}});
  const VulkanComputePipeline pipeline(layout, splat::SplatPreparationKernels::ScanBlocks(), {},
                                       device.pipeline_cache());
  EXPECT_NE(pipeline.pipeline(), VK_NULL_HANDLE);
}

TEST(VulkanDevice, HandsOutItsQueuesByRole) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  EXPECT_EQ(&device->queue(), &device->queues().Get(VulkanQueueRole::kInteractive));
  EXPECT_EQ(device->queue().queue(), device->handles().queue());
  const bool has_separate_background =
      &device->queue(VulkanQueueRole::kBackground) != &device->queue(VulkanQueueRole::kInteractive);
  EXPECT_EQ(has_separate_background, device->queues().has_separate_background_queue());
  EXPECT_EQ(&device->handles(), &device->context().handles());
  EXPECT_EQ(&device->allocator().handles(), &device->handles());
  EXPECT_EQ(device->device_name(), device->context().device_name());
  EXPECT_NE(device->pipeline_cache(), VK_NULL_HANDLE);
}

TEST(VulkanDevice, ReleasesRetiredResourcesOnceTheQueuePassesThem) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  bool released = false;
  device->Retire(RetirementProbe(&released));
  device->CollectRetired();
  EXPECT_FALSE(released);
  VulkanFrameRing frames(device->queue(), 1);
  frames.Begin();
  frames.SubmitAndWait();
  device->WaitIdle();
  device->CollectRetired();
  EXPECT_TRUE(released);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanDevice, NamesItsPipelineCacheFileAfterTheDeviceUuid) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanDeviceContext& context = device->context();
  EXPECT_TRUE(VulkanDevice::PipelineCachePath(context, "").empty());
  const std::optional<std::filesystem::path> user_cache =
      platform::current::UserCacheDirectoryReader::Run();
  if (!user_cache.has_value()) {
    GTEST_SKIP() << "the environment names no user cache folder";
  }
  const std::filesystem::path expected =
      *user_cache /
      ("vulkan_pipeline_cache_viewport_" + HexText(context.device().device_uuid()) + ".bin");
  EXPECT_EQ(VulkanDevice::PipelineCachePath(context, "viewport"), expected);
  EXPECT_TRUE(device->pipeline_cache_path().empty());
  EXPECT_FALSE(device->SavePipelineCache());
}

TEST(VulkanDevice, SavesItsPipelineCacheAndSeedsTheNextDeviceFromIt) {
  if (vulkan::test_support::SharedVulkanRenderDevice() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanDeviceOptions options;
  options.set_pipeline_cache_name("unit_test_" + std::to_string(std::random_device{}()));
  std::filesystem::path path;
  std::size_t saved_size = 0;
  {
    const vulkan::test_support::SharedVulkanDevice first =
        vulkan::test_support::CreateValidatedVulkanDevice(options);
    ASSERT_NE(first.device, nullptr) << first.unavailable_reason;
    path = first.device->pipeline_cache_path();
    ASSERT_FALSE(path.empty());
    EXPECT_EQ(path, VulkanDevice::PipelineCachePath(first.device->context(),
                                                    options.pipeline_cache_name()));
    BuildScanPipeline(*first.device);
    EXPECT_TRUE(first.device->SavePipelineCache());
    ASSERT_TRUE(std::filesystem::exists(path));
    saved_size = first.device->PipelineCacheData().size();
    EXPECT_GT(saved_size, 0u);
    EXPECT_EQ(std::filesystem::file_size(path), saved_size);
    const std::string partial_prefix =
        "." + core::io::PathTextConverter::Run(path.stem()) + ".tmp-";
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(path.parent_path())) {
      EXPECT_NE(core::io::PathTextConverter::Run(entry.path().filename()).rfind(partial_prefix, 0),
                0u)
          << "a save leaves no partial file behind";
    }
    EXPECT_EQ(first.device->validation_error_count(), 0)
        << vulkan::test_support::ValidationReport(*first.device);
  }
  {
    const vulkan::test_support::SharedVulkanDevice second =
        vulkan::test_support::CreateValidatedVulkanDevice(options);
    ASSERT_NE(second.device, nullptr) << second.unavailable_reason;
    EXPECT_EQ(second.device->pipeline_cache_path(), path);
    EXPECT_GE(second.device->PipelineCacheData().size(), saved_size);
    EXPECT_EQ(second.device->validation_error_count(), 0)
        << vulkan::test_support::ValidationReport(*second.device);
  }
  std::error_code error;
  std::filesystem::remove(path, error);
}

}  // namespace phase::infrastructure::vulkan
