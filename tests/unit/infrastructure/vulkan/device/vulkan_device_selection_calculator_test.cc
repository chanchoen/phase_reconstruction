#include "infrastructure/vulkan/device/vulkan_device_selection_calculator.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace phase::infrastructure::vulkan {

static VulkanDeviceDescription DescriptionOf(const std::string& name, VulkanDeviceType type,
                                             std::uint8_t uuid_byte) {
  VulkanDeviceDescription description;
  description.set_name(name);
  description.set_type(type);
  description.device_uuid().fill(uuid_byte);
  return description;
}

TEST(VulkanDeviceSelectionCalculatorTest, ReportsAnEmptyDeviceList) {
  const VulkanDeviceSelection selection = VulkanDeviceSelectionCalculator::Run({}, {});
  EXPECT_FALSE(selection.index().has_value());
  EXPECT_EQ(selection.unavailable_reason(), "The Vulkan runtime reports no devices.");
}

TEST(VulkanDeviceSelectionCalculatorTest, PrefersTheMostCapableSuitableType) {
  std::vector<VulkanDeviceDescription> descriptions = {
      DescriptionOf("cpu", VulkanDeviceType::kCpu, 1),
      DescriptionOf("integrated", VulkanDeviceType::kIntegratedGpu, 2),
      DescriptionOf("discrete", VulkanDeviceType::kDiscreteGpu, 3)};
  descriptions[2].set_unsuitable_reason("it lacks a queue");
  const VulkanDeviceSelection selection = VulkanDeviceSelectionCalculator::Run(descriptions, {});
  ASSERT_TRUE(selection.index().has_value());
  EXPECT_EQ(*selection.index(), 1u);
}

TEST(VulkanDeviceSelectionCalculatorTest, ListsEveryUnsuitableReason) {
  std::vector<VulkanDeviceDescription> descriptions = {
      DescriptionOf("a", VulkanDeviceType::kDiscreteGpu, 1),
      DescriptionOf("b", VulkanDeviceType::kCpu, 2)};
  descriptions[0].set_unsuitable_reason("x");
  descriptions[1].set_unsuitable_reason("y");
  const VulkanDeviceSelection selection = VulkanDeviceSelectionCalculator::Run(descriptions, {});
  EXPECT_FALSE(selection.index().has_value());
  EXPECT_EQ(selection.unavailable_reason(),
            "No Vulkan device can serve the renderer (a: x; b: y).");
}

TEST(VulkanDeviceSelectionCalculatorTest, SelectsTheRequestedUuidEvenIfLessCapable) {
  const std::vector<VulkanDeviceDescription> descriptions = {
      DescriptionOf("discrete", VulkanDeviceType::kDiscreteGpu, 1),
      DescriptionOf("cpu", VulkanDeviceType::kCpu, 2)};
  VulkanDeviceOptions options;
  options.set_device_uuid(descriptions[1].device_uuid());
  const VulkanDeviceSelection selection =
      VulkanDeviceSelectionCalculator::Run(descriptions, options);
  ASSERT_TRUE(selection.index().has_value());
  EXPECT_EQ(*selection.index(), 1u);
}

TEST(VulkanDeviceSelectionCalculatorTest, RefusesAnUnsuitableRequestedDevice) {
  std::vector<VulkanDeviceDescription> descriptions = {
      DescriptionOf("gpu", VulkanDeviceType::kDiscreteGpu, 1)};
  descriptions[0].set_unsuitable_reason("it is old");
  VulkanDeviceOptions options;
  options.set_device_uuid(descriptions[0].device_uuid());
  const VulkanDeviceSelection selection =
      VulkanDeviceSelectionCalculator::Run(descriptions, options);
  EXPECT_FALSE(selection.index().has_value());
  EXPECT_EQ(selection.unavailable_reason(),
            "The requested Vulkan device gpu cannot serve the renderer: it is old.");
}

TEST(VulkanDeviceSelectionCalculatorTest, NamesTheMissingRequestedIdentifier) {
  const std::vector<VulkanDeviceDescription> descriptions = {
      DescriptionOf("gpu", VulkanDeviceType::kDiscreteGpu, 1)};
  VulkanDeviceOptions by_luid;
  by_luid.set_adapter_luid(std::array<std::uint8_t, 8>{1, 2, 3, 4, 5, 6, 7, 8});
  EXPECT_EQ(VulkanDeviceSelectionCalculator::Run(descriptions, by_luid).unavailable_reason(),
            "No Vulkan device has the requested adapter LUID.");
  VulkanDeviceOptions by_uuid;
  by_uuid.set_device_uuid(std::array<std::uint8_t, 16>{});
  EXPECT_EQ(VulkanDeviceSelectionCalculator::Run(descriptions, by_uuid).unavailable_reason(),
            "No Vulkan device has the requested device UUID.");
}

TEST(VulkanDeviceSelectionCalculatorTest, RanksDiscreteBeforeIntegratedBeforeVirtualBeforeCpu) {
  EXPECT_LT(VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType::kDiscreteGpu),
            VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType::kIntegratedGpu));
  EXPECT_LT(VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType::kIntegratedGpu),
            VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType::kVirtualGpu));
  EXPECT_LT(VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType::kVirtualGpu),
            VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType::kCpu));
  EXPECT_LT(VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType::kCpu),
            VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType::kOther));
}

}  // namespace phase::infrastructure::vulkan
