#include "core/geometry/subset_selection/evenly_spaced_index_calculator.h"

#include <algorithm>

namespace phase::core::geometry {

std::vector<std::size_t> EvenlySpacedIndexCalculator::Run(std::size_t count,
                                                          std::size_t wanted_count) {
  const std::size_t selected_count = std::min(count, wanted_count);
  std::vector<std::size_t> indices;
  indices.reserve(selected_count);
  for (std::size_t slot = 0; slot < selected_count; ++slot) {
    indices.push_back(slot * count / selected_count);
  }
  return indices;
}

}  // namespace phase::core::geometry
