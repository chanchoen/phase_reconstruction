#include "core/geometry/image/area_average_weight_calculator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace phase::core::geometry {

std::vector<std::vector<AreaAverageWeight>> AreaAverageWeightCalculator::Run(
    std::int64_t source_length, std::int64_t target_length) {
  if (source_length <= 0 || target_length <= 0) {
    return {};
  }
  std::vector<std::vector<AreaAverageWeight>> weights(static_cast<std::size_t>(target_length));
  const double source = static_cast<double>(source_length);
  const double target = static_cast<double>(target_length);
  for (std::int64_t target_index = 0; target_index < target_length; ++target_index) {
    const double begin = static_cast<double>(target_index) * source / target;
    const double end = static_cast<double>(target_index + 1) * source / target;
    const double span = end - begin;
    const std::int64_t first = static_cast<std::int64_t>(std::floor(begin));
    const std::int64_t last =
        std::min(source_length, static_cast<std::int64_t>(std::ceil(end))) - 1;
    for (std::int64_t source_index = first; source_index <= last; ++source_index) {
      const double overlap = std::min(end, static_cast<double>(source_index + 1)) -
                             std::max(begin, static_cast<double>(source_index));
      if (overlap > 0.0) {
        AreaAverageWeight weight;
        weight.set_source(source_index);
        weight.set_weight(static_cast<float>(overlap / span));
        weights[static_cast<std::size_t>(target_index)].push_back(weight);
      }
    }
  }
  return weights;
}

std::int64_t AreaAverageWeight::source() const {
  return source_;
}

void AreaAverageWeight::set_source(std::int64_t source) {
  source_ = source;
}

float AreaAverageWeight::weight() const {
  return weight_;
}

void AreaAverageWeight::set_weight(float weight) {
  weight_ = weight;
}

}  // namespace phase::core::geometry
