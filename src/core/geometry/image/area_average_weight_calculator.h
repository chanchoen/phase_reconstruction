#ifndef CORE_GEOMETRY_IMAGE_AREA_AVERAGE_WEIGHT_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_AREA_AVERAGE_WEIGHT_CALCULATOR_H_

#include <cstdint>
#include <vector>

namespace phase::core::geometry {

class AreaAverageWeight {
 public:
  std::int64_t source() const;
  void set_source(std::int64_t source);
  float weight() const;
  void set_weight(float weight);

 private:
  std::int64_t source_ = 0;
  float weight_ = 0.0f;
};

class AreaAverageWeightCalculator {
 public:
  static std::vector<std::vector<AreaAverageWeight>> Run(std::int64_t source_length,
                                                         std::int64_t target_length);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_AREA_AVERAGE_WEIGHT_CALCULATOR_H_
