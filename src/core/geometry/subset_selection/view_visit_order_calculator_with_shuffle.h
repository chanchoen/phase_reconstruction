#ifndef CORE_GEOMETRY_SUBSET_SELECTION_VIEW_VISIT_ORDER_CALCULATOR_WITH_SHUFFLE_H_
#define CORE_GEOMETRY_SUBSET_SELECTION_VIEW_VISIT_ORDER_CALCULATOR_WITH_SHUFFLE_H_

#include <cstdint>
#include <random>
#include <vector>

namespace phase::core::geometry {

class ViewVisitOrderCalculatorWithShuffle {
 public:
  static std::vector<int> Run(int view_count, std::mt19937* random_engine);

 private:
  static std::uint32_t SampleBelow(std::uint32_t bound, std::mt19937* random_engine);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SUBSET_SELECTION_VIEW_VISIT_ORDER_CALCULATOR_WITH_SHUFFLE_H_
