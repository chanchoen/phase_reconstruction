#ifndef DOMAIN_FRAME_RENDERED_IMAGE_H_
#define DOMAIN_FRAME_RENDERED_IMAGE_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::frame {

class RenderedImage {
 public:
  bool IsValid() const;
  bool IsComparableTo(const RenderedImage& other) const;

  const Eigen::MatrixXf& red() const;
  Eigen::MatrixXf& red();
  void set_red(const Eigen::MatrixXf& red);
  const Eigen::MatrixXf& green() const;
  Eigen::MatrixXf& green();
  void set_green(const Eigen::MatrixXf& green);
  const Eigen::MatrixXf& blue() const;
  Eigen::MatrixXf& blue();
  void set_blue(const Eigen::MatrixXf& blue);
  const Eigen::MatrixXf& alpha() const;
  Eigen::MatrixXf& alpha();
  void set_alpha(const Eigen::MatrixXf& alpha);

 private:
  Eigen::MatrixXf red_;
  Eigen::MatrixXf green_;
  Eigen::MatrixXf blue_;
  Eigen::MatrixXf alpha_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_RENDERED_IMAGE_H_
