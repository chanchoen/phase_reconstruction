#include "core/geometry/statistics/median_calculator.h"

#include <algorithm>
#include <cstddef>

namespace phase::core::geometry {

float MedianCalculator::Run(std::vector<float> values) {
  if (values.empty()) {
    return 0.0f;
  }
  const std::size_t middle = values.size() / 2;
  std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(middle),
                   values.end());
  return values[middle];
}

}  // namespace phase::core::geometry
