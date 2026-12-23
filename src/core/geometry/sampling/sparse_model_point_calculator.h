#ifndef CORE_GEOMETRY_SAMPLING_SPARSE_MODEL_POINT_CALCULATOR_H_
#define CORE_GEOMETRY_SAMPLING_SPARSE_MODEL_POINT_CALCULATOR_H_

#include <cstdint>

#include "domain/frame/sparse_model.h"
#include "domain/geometry/point_cloud.h"

namespace phase::core::geometry {

class SparseModelPointCalculator {
 public:
  static void Run(const domain::geometry::PointCloud& cloud, domain::frame::SparseModel* model);

  static constexpr std::uint8_t kMissingColorValue_ = 128;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_SPARSE_MODEL_POINT_CALCULATOR_H_
