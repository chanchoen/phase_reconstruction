#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_GRADIENTS_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_GRADIENTS_H_

#include "domain/frame/photometric_loss.h"
#include "domain/splat/gaussian_set_gradients.h"

namespace phase::core::module {

class IterationGradients {
 public:
  int view_index() const;
  void set_view_index(int view_index);
  const domain::frame::PhotometricLoss& loss() const;
  domain::frame::PhotometricLoss& loss();
  void set_loss(const domain::frame::PhotometricLoss& loss);
  double peak_signal_to_noise_ratio() const;
  void set_peak_signal_to_noise_ratio(double peak_signal_to_noise_ratio);
  const domain::splat::GaussianSetGradients& gradients() const;
  domain::splat::GaussianSetGradients& gradients();
  void set_gradients(const domain::splat::GaussianSetGradients& gradients);

 private:
  int view_index_ = 0;
  domain::frame::PhotometricLoss loss_;
  double peak_signal_to_noise_ratio_ = 0.0;
  domain::splat::GaussianSetGradients gradients_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_GRADIENTS_H_
