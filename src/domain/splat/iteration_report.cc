#include "domain/splat/iteration_report.h"

namespace phase::domain::splat {

bool IterationReport::IsValid() const {
  return iteration_ >= 0 && view_index_ >= 0 && gaussian_count_ >= 0 && added_count_ >= 0 &&
         pruned_count_ >= 0;
}

int IterationReport::iteration() const {
  return iteration_;
}

void IterationReport::set_iteration(int iteration) {
  iteration_ = iteration;
}

int IterationReport::view_index() const {
  return view_index_;
}

void IterationReport::set_view_index(int view_index) {
  view_index_ = view_index;
}

double IterationReport::l1_loss() const {
  return l1_loss_;
}

void IterationReport::set_l1_loss(double l1_loss) {
  l1_loss_ = l1_loss;
}

double IterationReport::dssim_loss() const {
  return dssim_loss_;
}

void IterationReport::set_dssim_loss(double dssim_loss) {
  dssim_loss_ = dssim_loss;
}

double IterationReport::photometric_loss() const {
  return photometric_loss_;
}

void IterationReport::set_photometric_loss(double photometric_loss) {
  photometric_loss_ = photometric_loss;
}

double IterationReport::peak_signal_to_noise_ratio() const {
  return peak_signal_to_noise_ratio_;
}

void IterationReport::set_peak_signal_to_noise_ratio(double peak_signal_to_noise_ratio) {
  peak_signal_to_noise_ratio_ = peak_signal_to_noise_ratio;
}

int IterationReport::gaussian_count() const {
  return gaussian_count_;
}

void IterationReport::set_gaussian_count(int gaussian_count) {
  gaussian_count_ = gaussian_count;
}

int IterationReport::added_count() const {
  return added_count_;
}

void IterationReport::set_added_count(int added_count) {
  added_count_ = added_count;
}

int IterationReport::pruned_count() const {
  return pruned_count_;
}

void IterationReport::set_pruned_count(int pruned_count) {
  pruned_count_ = pruned_count;
}

}  // namespace phase::domain::splat
