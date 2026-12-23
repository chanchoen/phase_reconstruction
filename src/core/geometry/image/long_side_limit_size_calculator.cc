#include "core/geometry/image/long_side_limit_size_calculator.h"

#include <algorithm>
#include <cmath>

namespace phase::core::geometry {

std::pair<int, int> LongSideLimitSizeCalculator::Run(int width, int height, int max_long_side) {
  if (max_long_side <= 0 || width <= 0 || height <= 0) {
    return {width, height};
  }
  const int bounded_width = std::min(width, max_long_side);
  const int bounded_height = std::min(height, max_long_side);
  const int fitted_width = CalculateScaledSide(bounded_height, width, height);
  const int fitted_height = CalculateScaledSide(bounded_width, height, width);
  return {std::max(1, std::min(fitted_width, bounded_width)),
          std::max(1, std::min(fitted_height, bounded_height))};
}

int LongSideLimitSizeCalculator::CalculateScaledSide(int side, int numerator, int denominator) {
  return static_cast<int>(std::llround(static_cast<double>(side) * static_cast<double>(numerator) /
                                       static_cast<double>(denominator)));
}

}  // namespace phase::core::geometry
