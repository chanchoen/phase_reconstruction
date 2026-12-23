#ifndef DOMAIN_FRAME_LOSS_WEIGHT_PLANE_H_
#define DOMAIN_FRAME_LOSS_WEIGHT_PLANE_H_

#include <cstdint>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::frame {

using LossWeightPlane = Eigen::Matrix<std::uint8_t, Eigen::Dynamic, Eigen::Dynamic>;

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_LOSS_WEIGHT_PLANE_H_
