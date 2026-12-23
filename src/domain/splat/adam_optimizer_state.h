#ifndef DOMAIN_SPLAT_ADAM_OPTIMIZER_STATE_H_
#define DOMAIN_SPLAT_ADAM_OPTIMIZER_STATE_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::splat {

class GaussianParameterMoments {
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

 private:
  Eigen::MatrixXf positions_;
  Eigen::MatrixXf log_scales_;
  Eigen::MatrixXf rotations_;
  Eigen::VectorXf logit_opacities_;
  Eigen::MatrixXf sh_coefficients_;
};

class AdamOptimizerState {
 public:
  bool IsStarted() const;
  bool IsValid() const;

  const GaussianParameterMoments& first_moments() const;
  GaussianParameterMoments& first_moments();
  void set_first_moments(const GaussianParameterMoments& first_moments);
  const GaussianParameterMoments& second_moments() const;
  GaussianParameterMoments& second_moments();
  void set_second_moments(const GaussianParameterMoments& second_moments);
  int step_count() const;
  void set_step_count(int step_count);

 private:
  GaussianParameterMoments first_moments_;
  GaussianParameterMoments second_moments_;
  int step_count_ = 0;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_ADAM_OPTIMIZER_STATE_H_
