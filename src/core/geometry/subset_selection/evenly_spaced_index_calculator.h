#ifndef CORE_GEOMETRY_SUBSET_SELECTION_EVENLY_SPACED_INDEX_CALCULATOR_H_
#define CORE_GEOMETRY_SUBSET_SELECTION_EVENLY_SPACED_INDEX_CALCULATOR_H_

#include <cstddef>
#include <vector>

namespace phase::core::geometry {

class EvenlySpacedIndexCalculator {
 public:
  static std::vector<std::size_t> Run(std::size_t count, std::size_t wanted_count);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SUBSET_SELECTION_EVENLY_SPACED_INDEX_CALCULATOR_H_
