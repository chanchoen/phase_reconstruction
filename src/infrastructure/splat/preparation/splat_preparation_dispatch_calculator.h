#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_DISPATCH_CALCULATOR_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_DISPATCH_CALCULATOR_H_

#include <cstddef>
#include <cstdint>

namespace phase::infrastructure::splat {

class SplatPreparationDispatchCalculator {
 public:
  static constexpr std::size_t kSubgroupPerGaussianMaxCount_ = 4096;
  static constexpr std::size_t kSubgroupPerSplatMaxCount_ = 16384;

  static bool IsSubgroupPerGaussian(std::size_t gaussian_count);
  static bool IsSubgroupPerSplat(std::size_t splat_count);

  static std::size_t CalculateBlockCount(std::size_t count, std::size_t block);
  static std::uint32_t CalculateThreadGroups(std::size_t thread_count);
  static std::uint32_t CalculateBlockGroups(std::size_t group_count);
  static std::size_t CalculateSubgroupWorkgroupCount(std::size_t splat_count,
                                                     std::size_t subgroup_size);
  static std::size_t CalculateProjectionGroupCount(std::size_t gaussian_count,
                                                   std::size_t subgroup_size);
  static std::uint32_t CalculateEntryGroups(std::size_t splat_count, std::size_t subgroup_size);
  static std::size_t CalculateRadixHistogramCount(std::size_t pair_count);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_DISPATCH_CALCULATOR_H_
