#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"

#include <gtest/gtest.h>

#include <cstddef>

namespace phase::infrastructure::splat {

TEST(VulkanResidentGaussiansTest, KeepsTheValuesItIsGiven) {
  VulkanResidentGaussians value;
  value.set_count(7);
  EXPECT_EQ(value.count(), 7);
  value.set_sh_degree(7);
  EXPECT_EQ(value.sh_degree(), 7);
  value.set_sh_column_count(7);
  EXPECT_EQ(value.sh_column_count(), 7);
}

TEST(VulkanResidentGaussiansTest, GradientBytesHoldTheViewDirectionAtEveryShDegree) {
  constexpr std::size_t kShDegreeZeroColumnCount = VulkanResidentGaussians::kGeometryColumns_ + 3;
  constexpr std::size_t kShDegreeThreeColumnCount = VulkanResidentGaussians::kGeometryColumns_ + 48;
  constexpr std::size_t kViewDirectionEnd = VulkanResidentGaussians::kViewDirectionColumn_ +
                                            VulkanResidentGaussians::kViewDirectionColumnCount_;
  constexpr std::size_t kRowCount = 1000;
  EXPECT_EQ(
      VulkanResidentGaussians::CalculateGradientByteCount(kShDegreeZeroColumnCount, kRowCount),
      kViewDirectionEnd * kRowCount * sizeof(float));
  EXPECT_EQ(
      VulkanResidentGaussians::CalculateGradientByteCount(kShDegreeThreeColumnCount, kRowCount),
      kShDegreeThreeColumnCount * kRowCount * sizeof(float));
}

}  // namespace phase::infrastructure::splat
