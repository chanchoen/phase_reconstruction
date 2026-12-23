#ifndef INFRASTRUCTURE_SFM_VULKAN_FLOAT_STATE_CONVERTER_H_
#define INFRASTRUCTURE_SFM_VULKAN_FLOAT_STATE_CONVERTER_H_

#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::infrastructure::sfm {

class FloatStateConverter {
 public:
  static std::vector<float> Run(const std::vector<Eigen::Vector3d>& vectors);
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_FLOAT_STATE_CONVERTER_H_
