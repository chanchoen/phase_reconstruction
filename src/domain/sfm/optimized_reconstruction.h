#ifndef DOMAIN_SFM_OPTIMIZED_RECONSTRUCTION_H_
#define DOMAIN_SFM_OPTIMIZED_RECONSTRUCTION_H_

#include <cstddef>

#include "domain/sfm/sfm_reconstruction.h"

namespace phase::domain::sfm {

class OptimizedReconstruction {
 public:
  const SfmReconstruction& reconstruction() const;
  SfmReconstruction& reconstruction();
  void set_reconstruction(const SfmReconstruction& reconstruction);
  std::size_t iteration_count() const;
  void set_iteration_count(std::size_t iteration_count);
  std::size_t linear_iteration_count() const;
  void set_linear_iteration_count(std::size_t linear_iteration_count);
  double initial_cost() const;
  void set_initial_cost(double initial_cost);
  double final_cost() const;
  void set_final_cost(double final_cost);
  bool is_stopped() const;
  void set_is_stopped(bool is_stopped);

 private:
  SfmReconstruction reconstruction_;
  std::size_t iteration_count_ = 0;
  std::size_t linear_iteration_count_ = 0;
  double initial_cost_ = 0.0;
  double final_cost_ = 0.0;
  bool is_stopped_ = false;
};

}  // namespace phase::domain::sfm

#endif  // DOMAIN_SFM_OPTIMIZED_RECONSTRUCTION_H_
