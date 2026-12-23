#include "domain/frame/image_loss.h"

#include <cmath>

namespace phase::domain::frame {

bool ImageLoss::IsValid() const {
  return std::isfinite(value_) && gradient_.IsValid();
}

double ImageLoss::value() const {
  return value_;
}

void ImageLoss::set_value(double value) {
  value_ = value;
}

const RenderedImage& ImageLoss::gradient() const {
  return gradient_;
}

RenderedImage& ImageLoss::gradient() {
  return gradient_;
}

void ImageLoss::set_gradient(const RenderedImage& gradient) {
  gradient_ = gradient;
}

}  // namespace phase::domain::frame
