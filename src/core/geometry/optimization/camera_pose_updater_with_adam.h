#ifndef CORE_GEOMETRY_OPTIMIZATION_CAMERA_POSE_UPDATER_WITH_ADAM_H_
#define CORE_GEOMETRY_OPTIMIZATION_CAMERA_POSE_UPDATER_WITH_ADAM_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/camera_pose_vector.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

class CameraPoseAdamState {
 public:
  const domain::frame::CameraPoseVector& first_moment() const;
  domain::frame::CameraPoseVector& first_moment();
  void set_first_moment(const domain::frame::CameraPoseVector& first_moment);
  const domain::frame::CameraPoseVector& second_moment() const;
  domain::frame::CameraPoseVector& second_moment();
  void set_second_moment(const domain::frame::CameraPoseVector& second_moment);
  int step_count() const;
  void set_step_count(int step_count);

 private:
  domain::frame::CameraPoseVector first_moment_ = domain::frame::CameraPoseVector::Zero();
  domain::frame::CameraPoseVector second_moment_ = domain::frame::CameraPoseVector::Zero();
  int step_count_ = 0;
};

class CameraPoseUpdaterWithAdam {
 public:
  static bool Run(const domain::frame::CameraPoseVector& pose_gradient, float learning_rate,
                  CameraPoseAdamState* state, domain::frame::PinholeCamera* camera);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_CAMERA_POSE_UPDATER_WITH_ADAM_H_
