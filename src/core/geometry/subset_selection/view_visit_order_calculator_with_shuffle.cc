#include "core/geometry/subset_selection/view_visit_order_calculator_with_shuffle.h"

#include <utility>

namespace phase::core::geometry {

std::vector<int> ViewVisitOrderCalculatorWithShuffle::Run(int view_count,
                                                          std::mt19937* random_engine) {
  if (view_count <= 0 || random_engine == nullptr) {
    return {};
  }
  std::vector<int> order(static_cast<std::size_t>(view_count));
  for (int index = 0; index < view_count; ++index) {
    order[static_cast<std::size_t>(index)] = index;
  }
  for (int index = view_count - 1; index > 0; --index) {
    const std::uint32_t other = SampleBelow(static_cast<std::uint32_t>(index) + 1u, random_engine);
    std::swap(order[static_cast<std::size_t>(index)], order[other]);
  }
  return order;
}

std::uint32_t ViewVisitOrderCalculatorWithShuffle::SampleBelow(std::uint32_t bound,
                                                               std::mt19937* random_engine) {
  const std::uint64_t word = static_cast<std::uint64_t>((*random_engine)());
  return static_cast<std::uint32_t>((word * static_cast<std::uint64_t>(bound)) >> 32);
}

}  // namespace phase::core::geometry
