#include "infrastructure/sfm/vulkan/float_state_converter.h"

namespace phase::infrastructure::sfm {

std::vector<float> FloatStateConverter::Run(const std::vector<Eigen::Vector3d>& vectors) {
  std::vector<float> values;
  values.reserve(3 * vectors.size());
  for (const auto& vector : vectors) {
    for (Eigen::Index axis = 0; axis < 3; ++axis) {
      values.push_back(static_cast<float>(vector(axis)));
    }
  }
  return values;
}

}  // namespace phase::infrastructure::sfm
