#ifndef DOMAIN_FRAME_CAMERA_POSE_VECTOR_H_
#define DOMAIN_FRAME_CAMERA_POSE_VECTOR_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::frame {

using CameraPoseVector = Eigen::Matrix<float, 6, 1>;

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_CAMERA_POSE_VECTOR_H_
