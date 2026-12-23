#ifndef CORE_GEOMETRY_SUBSET_SELECTION_OBSERVED_POINT_ROW_CALCULATOR_H_
#define CORE_GEOMETRY_SUBSET_SELECTION_OBSERVED_POINT_ROW_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/sparse_model.h"

namespace phase::core::geometry {

class ObservedPointRowCalculator {
 public:
  static std::vector<std::vector<Eigen::Index>> Run(
      const domain::frame::SparseModel& model, const std::vector<std::string>& view_image_names);

 private:
  static std::unordered_map<std::uint32_t, std::size_t> CalculateViewOfImageId(
      const domain::frame::SparseModel& model, const std::vector<std::string>& view_image_names);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SUBSET_SELECTION_OBSERVED_POINT_ROW_CALCULATOR_H_
