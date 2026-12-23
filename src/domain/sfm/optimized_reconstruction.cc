#include "domain/sfm/optimized_reconstruction.h"

namespace phase::domain::sfm {

const SfmReconstruction& OptimizedReconstruction::reconstruction() const {
  return reconstruction_;
}

SfmReconstruction& OptimizedReconstruction::reconstruction() {
  return reconstruction_;
}

void OptimizedReconstruction::set_reconstruction(const SfmReconstruction& reconstruction) {
  reconstruction_ = reconstruction;
}

std::size_t OptimizedReconstruction::iteration_count() const {
  return iteration_count_;
}

void OptimizedReconstruction::set_iteration_count(std::size_t iteration_count) {
  iteration_count_ = iteration_count;
}

std::size_t OptimizedReconstruction::linear_iteration_count() const {
  return linear_iteration_count_;
}

void OptimizedReconstruction::set_linear_iteration_count(std::size_t linear_iteration_count) {
  linear_iteration_count_ = linear_iteration_count;
}

double OptimizedReconstruction::initial_cost() const {
  return initial_cost_;
}

void OptimizedReconstruction::set_initial_cost(double initial_cost) {
  initial_cost_ = initial_cost;
}

double OptimizedReconstruction::final_cost() const {
  return final_cost_;
}

void OptimizedReconstruction::set_final_cost(double final_cost) {
  final_cost_ = final_cost;
}

bool OptimizedReconstruction::is_stopped() const {
  return is_stopped_;
}

void OptimizedReconstruction::set_is_stopped(bool is_stopped) {
  is_stopped_ = is_stopped;
}

}  // namespace phase::domain::sfm
