#ifndef DOMAIN_SPLAT_GAUSSIAN_SET_GRADIENTS_H_
#define DOMAIN_SPLAT_GAUSSIAN_SET_GRADIENTS_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/camera_pose_vector.h"

namespace phase::domain::splat {

class GaussianSetGradients {
 public:
  bool IsValid() const;

  const Eigen::MatrixXf& positions() const;
  Eigen::MatrixXf& positions();
  void set_positions(const Eigen::MatrixXf& positions);
  const Eigen::MatrixXf& log_scales() const;
  Eigen::MatrixXf& log_scales();
  void set_log_scales(const Eigen::MatrixXf& log_scales);
  const Eigen::MatrixXf& rotations() const;
  Eigen::MatrixXf& rotations();
  void set_rotations(const Eigen::MatrixXf& rotations);
  const Eigen::VectorXf& logit_opacities() const;
  Eigen::VectorXf& logit_opacities();
  void set_logit_opacities(const Eigen::VectorXf& logit_opacities);
  const Eigen::MatrixXf& sh_coefficients() const;
  Eigen::MatrixXf& sh_coefficients();
  void set_sh_coefficients(const Eigen::MatrixXf& sh_coefficients);
  const Eigen::MatrixXf& mean_pixels() const;
  Eigen::MatrixXf& mean_pixels();
  void set_mean_pixels(const Eigen::MatrixXf& mean_pixels);
  const frame::CameraPoseVector& camera_pose() const;
  frame::CameraPoseVector& camera_pose();
  void set_camera_pose(const frame::CameraPoseVector& camera_pose);

 private:
  Eigen::MatrixXf positions_;
  Eigen::MatrixXf log_scales_;
  Eigen::MatrixXf rotations_;
  Eigen::VectorXf logit_opacities_;
  Eigen::MatrixXf sh_coefficients_;
  Eigen::MatrixXf mean_pixels_;
  frame::CameraPoseVector camera_pose_ = frame::CameraPoseVector::Zero();
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_GAUSSIAN_SET_GRADIENTS_H_
