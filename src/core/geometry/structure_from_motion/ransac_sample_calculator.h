#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RANSAC_SAMPLE_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RANSAC_SAMPLE_CALCULATOR_H_

#include <algorithm>
#include <array>
#include <cstddef>
#include <random>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class RansacSampleCalculator {
 public:
  template <Eigen::Index SampleSize>
  static std::array<Eigen::Index, SampleSize> Run(std::mt19937* generator,
                                                  Eigen::Index point_count) {
    std::uniform_int_distribution<Eigen::Index> distribution(0, point_count - 1);
    std::array<Eigen::Index, SampleSize> sample{};
    for (std::size_t member = 0; member < sample.size();) {
      const Eigen::Index candidate = distribution(*generator);
      if (std::find(sample.begin(), sample.begin() + member, candidate) ==
          sample.begin() + member) {
        sample[member] = candidate;
        ++member;
      }
    }
    return sample;
  }
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RANSAC_SAMPLE_CALCULATOR_H_
