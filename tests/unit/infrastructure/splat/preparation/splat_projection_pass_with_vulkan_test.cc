#include "infrastructure/splat/preparation/splat_projection_pass_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "infrastructure/splat/preparation/splat_compositing_input_calculator.h"
#include "infrastructure/splat/preparation/splat_gaussian_uploader_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"
#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/splat/preparation/splat_tile_list_calculator.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {
static SplatProjectionRequest MakeProjectionRequest(const vulkan::VulkanDevice& device,
                                                    const SplatGaussianUploaderWithVulkan& uploader,
                                                    const domain::frame::PinholeCamera& camera,
                                                    const domain::splat::RenderSettings& settings) {
  const std::size_t count = static_cast<std::size_t>(uploader.gaussian_count());
  SplatProjectionSetup setup;
  setup.set_gaussian_count(uploader.gaussian_count());
  setup.set_sh_degree(uploader.sh_degree());
  setup.set_sh_column_count(uploader.sh_column_count());
  setup.set_tile_grid(SplatProjectionParameterCalculator::CalculateTileGrid(
      settings.image_width(), settings.image_height()));
  setup.set_is_subgroup_per_gaussian(
      SplatPreparationDispatchCalculator::IsSubgroupPerGaussian(count));
  SplatProjectionRequest request;
  request.set_parameters(
      SplatProjectionParameterCalculator::CalculateParameters(camera, settings, setup));
  request.set_gaussian_count(count);
  request.set_group_count(SplatPreparationDispatchCalculator::CalculateProjectionGroupCount(
      count, device.handles().subgroup().size()));
  request.set_gaussian_bytes(uploader.gaussian_bytes());
  return request;
}

static SplatProjectionCounts ProjectAndCount(vulkan::VulkanDevice& device,
                                             SplatPreparationResourcesWithVulkan& resources,
                                             SplatProjectionPassWithVulkan& projection,
                                             const SplatProjectionRequest& request) {
  const vulkan::VulkanBuffer& device_counts =
      resources.Buffer(SplatPreparationResourcesWithVulkan::kDeviceCounts,
                       SplatPreparationKernels::kDeviceCountBytes_);
  {
    vulkan::VulkanComputeRecording recording(device, resources.frames(), resources.uploads());
    projection.Record(recording, resources, request, device_counts);
    recording.SubmitAndWait();
  }
  const std::vector<std::uint32_t> words =
      test_support::ReadPreparationValues<std::uint32_t>(device, resources, device_counts, 2);
  SplatProjectionCounts counts;
  counts.set_visible_count(words[SplatPreparationKernels::kVisibleCountSlot_]);
  counts.set_entry_count(words[SplatPreparationKernels::kEntryCountSlot_]);
  return counts;
}

TEST(SplatProjectionPassWithVulkanTest, CountsMatchTheCpuVisibleSplatsAndTileEntries) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(64, 48, 58.0f);
  domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 150, 2, 31u);
  test_support::AppendOffFrustumGaussian(&gaussians, camera);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatGaussianUploaderWithVulkan uploader(*device);
  uploader.UploadParts(resources, {&gaussians}, {0});
  SplatProjectionPassWithVulkan projection(*device);
  const SplatProjectionCounts counts = ProjectAndCount(
      *device, resources, projection, MakeProjectionRequest(*device, uploader, camera, settings));
  const SplatCompositingInput cpu =
      SplatCompositingInputCalculator::Run(gaussians, camera, settings);
  const SplatTileLists cpu_lists =
      SplatTileListCalculator::Run(cpu, settings.image_width(), settings.image_height());
  EXPECT_EQ(counts.visible_count(), cpu.sorted_splats.size());
  EXPECT_EQ(counts.entry_count(), cpu_lists.tile_splats.size());
}

TEST(SplatProjectionPassWithVulkanTest, NoGaussiansProjectNothing) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatProjectionPassWithVulkan projection(*device);
  SplatProjectionRequest request;
  request.set_group_count(1);
  const SplatProjectionCounts counts = ProjectAndCount(*device, resources, projection, request);
  EXPECT_EQ(counts.visible_count(), 0u);
  EXPECT_EQ(counts.entry_count(), 0u);
}

}  // namespace phase::infrastructure::splat
