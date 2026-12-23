#include "core/module/reconstruction/training/iteration_gradients.h"

namespace phase::core::module {

int IterationGradients::view_index() const {
  return view_index_;
}

void IterationGradients::set_view_index(int view_index) {
  view_index_ = view_index;
}

const domain::frame::PhotometricLoss& IterationGradients::loss() const {
  return loss_;
}

domain::frame::PhotometricLoss& IterationGradients::loss() {
  return loss_;
}

void IterationGradients::set_loss(const domain::frame::PhotometricLoss& loss) {
  loss_ = loss;
}

double IterationGradients::peak_signal_to_noise_ratio() const {
  return peak_signal_to_noise_ratio_;
}

void IterationGradients::set_peak_signal_to_noise_ratio(double peak_signal_to_noise_ratio) {
  peak_signal_to_noise_ratio_ = peak_signal_to_noise_ratio;
}

const domain::splat::GaussianSetGradients& IterationGradients::gradients() const {
  return gradients_;
}

domain::splat::GaussianSetGradients& IterationGradients::gradients() {
  return gradients_;
}

void IterationGradients::set_gradients(const domain::splat::GaussianSetGradients& gradients) {
  gradients_ = gradients;
}

}  // namespace phase::core::module
