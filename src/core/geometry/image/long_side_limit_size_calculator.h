#ifndef CORE_GEOMETRY_IMAGE_LONG_SIDE_LIMIT_SIZE_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_LONG_SIDE_LIMIT_SIZE_CALCULATOR_H_

#include <utility>

namespace phase::core::geometry {

class LongSideLimitSizeCalculator {
 public:
  static std::pair<int, int> Run(int width, int height, int max_long_side);

 private:
  static int CalculateScaledSide(int side, int numerator, int denominator);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_LONG_SIDE_LIMIT_SIZE_CALCULATOR_H_
