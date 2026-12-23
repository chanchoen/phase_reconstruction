#include "domain/splat/gaussian_set.h"

namespace phase::domain::splat {

Eigen::Index GaussianSet::ShColumnCount(int degree) {
  return static_cast<Eigen::Index>(3 * (degree + 1) * (degree + 1));
}

Eigen::Index GaussianSet::size() const {
  return positions_.rows();
}

bool GaussianSet::IsValid() const {
  const Eigen::Index count = positions_.rows();
  const Eigen::Index sh_columns = ShColumnCount(sh_degree_);
  return sh_degree_ >= 0 && sh_degree_ <= kMaxShDegree_ && positions_.cols() == 3 &&
         log_scales_.rows() == count && log_scales_.cols() == 3 && rotations_.rows() == count &&
         rotations_.cols() == kRotationColumnCount_ && logit_opacities_.size() == count &&
         sh_coefficients_.rows() == count && sh_coefficients_.cols() == sh_columns;
}

const Eigen::MatrixXf& GaussianSet::positions() const {
  return positions_;
}

Eigen::MatrixXf& GaussianSet::positions() {
  return positions_;
}

const Eigen::MatrixXf& GaussianSet::log_scales() const {
  return log_scales_;
}

Eigen::MatrixXf& GaussianSet::log_scales() {
  return log_scales_;
}

const Eigen::MatrixXf& GaussianSet::rotations() const {
  return rotations_;
}

Eigen::MatrixXf& GaussianSet::rotations() {
  return rotations_;
}

const Eigen::VectorXf& GaussianSet::logit_opacities() const {
  return logit_opacities_;
}

Eigen::VectorXf& GaussianSet::logit_opacities() {
  return logit_opacities_;
}

const Eigen::MatrixXf& GaussianSet::sh_coefficients() const {
  return sh_coefficients_;
}

Eigen::MatrixXf& GaussianSet::sh_coefficients() {
  return sh_coefficients_;
}

int GaussianSet::sh_degree() const {
  return sh_degree_;
}

void GaussianSet::set_sh_degree(int degree) {
  sh_degree_ = degree;
}

}  // namespace phase::domain::splat
