#ifndef DOMAIN_SPLAT_GAUSSIAN_SET_H_
#define DOMAIN_SPLAT_GAUSSIAN_SET_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/geometry_object.h"

namespace phase::domain::splat {

class GaussianSet : public geometry::GeometryObject {
 public:
  static constexpr std::size_t kBaseParameterCount_ = 11;
  static constexpr int kRotationColumnCount_ = 4;
  static Eigen::Index ShColumnCount(int degree);

  Eigen::Index size() const override;

  bool IsValid() const override;

  const Eigen::MatrixXf& positions() const;
  Eigen::MatrixXf& positions();
  const Eigen::MatrixXf& log_scales() const;
  Eigen::MatrixXf& log_scales();
  const Eigen::MatrixXf& rotations() const;
  Eigen::MatrixXf& rotations();
  const Eigen::VectorXf& logit_opacities() const;
  Eigen::VectorXf& logit_opacities();
  const Eigen::MatrixXf& sh_coefficients() const;
  Eigen::MatrixXf& sh_coefficients();
  int sh_degree() const;
  void set_sh_degree(int degree);

  static constexpr int kMaxShDegree_ = 3;

 private:
  Eigen::MatrixXf positions_;
  Eigen::MatrixXf log_scales_;
  Eigen::MatrixXf rotations_;
  Eigen::VectorXf logit_opacities_;
  Eigen::MatrixXf sh_coefficients_;
  int sh_degree_ = kMaxShDegree_;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_GAUSSIAN_SET_H_
