#include "domain/frame/rendered_image.h"

namespace phase::domain::frame {

bool RenderedImage::IsValid() const {
  const Eigen::Index rows = red_.rows();
  const Eigen::Index cols = red_.cols();
  const bool has_alpha = alpha_.size() > 0;
  return green_.rows() == rows && green_.cols() == cols && blue_.rows() == rows &&
         blue_.cols() == cols && (!has_alpha || (alpha_.rows() == rows && alpha_.cols() == cols));
}

bool RenderedImage::IsComparableTo(const RenderedImage& other) const {
  const Eigen::Index rows = red_.rows();
  const Eigen::Index cols = red_.cols();
  return rows > 0 && cols > 0 && green_.rows() == rows && green_.cols() == cols &&
         blue_.rows() == rows && blue_.cols() == cols && other.red_.rows() == rows &&
         other.red_.cols() == cols && other.green_.rows() == rows && other.green_.cols() == cols &&
         other.blue_.rows() == rows && other.blue_.cols() == cols;
}

const Eigen::MatrixXf& RenderedImage::red() const {
  return red_;
}

Eigen::MatrixXf& RenderedImage::red() {
  return red_;
}

void RenderedImage::set_red(const Eigen::MatrixXf& red) {
  red_ = red;
}

const Eigen::MatrixXf& RenderedImage::green() const {
  return green_;
}

Eigen::MatrixXf& RenderedImage::green() {
  return green_;
}

void RenderedImage::set_green(const Eigen::MatrixXf& green) {
  green_ = green;
}

const Eigen::MatrixXf& RenderedImage::blue() const {
  return blue_;
}

Eigen::MatrixXf& RenderedImage::blue() {
  return blue_;
}

void RenderedImage::set_blue(const Eigen::MatrixXf& blue) {
  blue_ = blue;
}

const Eigen::MatrixXf& RenderedImage::alpha() const {
  return alpha_;
}

Eigen::MatrixXf& RenderedImage::alpha() {
  return alpha_;
}

void RenderedImage::set_alpha(const Eigen::MatrixXf& alpha) {
  alpha_ = alpha;
}

}  // namespace phase::domain::frame
