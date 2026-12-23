#include "domain/frame/photometric_loss.h"

#include <cmath>

namespace phase::domain::frame {

bool PhotometricLoss::IsValid() const {
  return std::isfinite(value_) && std::isfinite(l1_value_) && std::isfinite(dssim_value_) &&
         gradient_.IsValid();
}

double PhotometricLoss::value() const {
  return value_;
}

void PhotometricLoss::set_value(double value) {
  value_ = value;
}

double PhotometricLoss::l1_value() const {
  return l1_value_;
}

void PhotometricLoss::set_l1_value(double l1_value) {
  l1_value_ = l1_value;
}

double PhotometricLoss::dssim_value() const {
  return dssim_value_;
}

void PhotometricLoss::set_dssim_value(double dssim_value) {
  dssim_value_ = dssim_value;
}

double PhotometricLoss::mean_squared_error() const {
  return mean_squared_error_;
}

void PhotometricLoss::set_mean_squared_error(double mean_squared_error) {
  mean_squared_error_ = mean_squared_error;
}

const RenderedImage& PhotometricLoss::gradient() const {
  return gradient_;
}

RenderedImage& PhotometricLoss::gradient() {
  return gradient_;
}

void PhotometricLoss::set_gradient(const RenderedImage& gradient) {
  gradient_ = gradient;
}

}  // namespace phase::domain::frame
