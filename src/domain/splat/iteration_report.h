#ifndef DOMAIN_SPLAT_ITERATION_REPORT_H_
#define DOMAIN_SPLAT_ITERATION_REPORT_H_

namespace phase::domain::splat {

class IterationReport {
 public:
  bool IsValid() const;

  int iteration() const;
  void set_iteration(int iteration);
  int view_index() const;
  void set_view_index(int view_index);
  double l1_loss() const;
  void set_l1_loss(double l1_loss);
  double dssim_loss() const;
  void set_dssim_loss(double dssim_loss);
  double photometric_loss() const;
  void set_photometric_loss(double photometric_loss);
  double peak_signal_to_noise_ratio() const;
  void set_peak_signal_to_noise_ratio(double peak_signal_to_noise_ratio);
  int gaussian_count() const;
  void set_gaussian_count(int gaussian_count);
  int added_count() const;
  void set_added_count(int added_count);
  int pruned_count() const;
  void set_pruned_count(int pruned_count);

 private:
  int iteration_ = 0;
  int view_index_ = 0;
  double l1_loss_ = 0.0;
  double dssim_loss_ = 0.0;
  double photometric_loss_ = 0.0;
  double peak_signal_to_noise_ratio_ = 0.0;
  int gaussian_count_ = 0;
  int added_count_ = 0;
  int pruned_count_ = 0;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_ITERATION_REPORT_H_
