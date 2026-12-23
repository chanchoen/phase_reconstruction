#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"

#include <algorithm>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"

namespace phase::infrastructure::splat {

std::size_t SplatPreparationDispatchCalculator::CalculateBlockCount(std::size_t count,
                                                                    std::size_t block) {
  return (count + block - 1) / block;
}

std::uint32_t SplatPreparationDispatchCalculator::CalculateThreadGroups(std::size_t thread_count) {
  return static_cast<std::uint32_t>(CalculateBlockCount(
      std::max<std::size_t>(thread_count, 1), SplatPreparationKernels::kThreadgroupSize_));
}

std::uint32_t SplatPreparationDispatchCalculator::CalculateBlockGroups(std::size_t group_count) {
  return static_cast<std::uint32_t>(std::max<std::size_t>(group_count, 1));
}

std::size_t SplatPreparationDispatchCalculator::CalculateSubgroupWorkgroupCount(
    std::size_t splat_count, std::size_t subgroup_size) {
  const std::size_t clamped_size =
      std::clamp<std::size_t>(subgroup_size, 1, SplatPreparationKernels::kThreadgroupSize_);
  return std::max<std::size_t>(
      CalculateBlockCount(splat_count, SplatPreparationKernels::kThreadgroupSize_ / clamped_size),
      1);
}

std::size_t SplatPreparationDispatchCalculator::CalculateProjectionGroupCount(
    std::size_t gaussian_count, std::size_t subgroup_size) {
  return IsSubgroupPerGaussian(gaussian_count)
             ? CalculateSubgroupWorkgroupCount(gaussian_count, subgroup_size)
             : CalculateBlockCount(gaussian_count, SplatPreparationKernels::kThreadgroupSize_);
}

std::uint32_t SplatPreparationDispatchCalculator::CalculateEntryGroups(std::size_t splat_count,
                                                                       std::size_t subgroup_size) {
  return IsSubgroupPerSplat(splat_count)
             ? static_cast<std::uint32_t>(
                   CalculateSubgroupWorkgroupCount(splat_count, subgroup_size))
             : CalculateThreadGroups(splat_count);
}

std::size_t SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(
    std::size_t pair_count) {
  return CalculateBlockCount(pair_count, SplatPreparationKernels::kBlockSize_) *
         SplatPreparationKernels::kRadixBinCount_;
}

bool SplatPreparationDispatchCalculator::IsSubgroupPerGaussian(std::size_t gaussian_count) {
  return gaussian_count <= kSubgroupPerGaussianMaxCount_;
}

bool SplatPreparationDispatchCalculator::IsSubgroupPerSplat(std::size_t splat_count) {
  return splat_count <= kSubgroupPerSplatMaxCount_;
}

}  // namespace phase::infrastructure::splat
