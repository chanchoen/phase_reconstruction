#ifndef CORE_GEOMETRY_STATISTICS_MEDIAN_CALCULATOR_H_
#define CORE_GEOMETRY_STATISTICS_MEDIAN_CALCULATOR_H_

#include <vector>

namespace phase::core::geometry {

class MedianCalculator {
 public:
  static float Run(std::vector<float> values);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STATISTICS_MEDIAN_CALCULATOR_H_
