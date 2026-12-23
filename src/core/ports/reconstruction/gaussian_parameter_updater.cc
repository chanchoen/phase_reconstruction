#include "core/ports/reconstruction/gaussian_parameter_updater.h"

namespace phase::core::ports {

bool StructureDensifyRequest::is_structure_tick() const {
  return is_structure_tick_;
}

void StructureDensifyRequest::set_is_structure_tick(bool is_structure_tick) {
  is_structure_tick_ = is_structure_tick;
}

int StructureDensifyRequest::max_gaussian_count() const {
  return max_gaussian_count_;
}

void StructureDensifyRequest::set_max_gaussian_count(int max_gaussian_count) {
  max_gaussian_count_ = max_gaussian_count;
}

float StructureDensifyRequest::gradient_threshold() const {
  return gradient_threshold_;
}

void StructureDensifyRequest::set_gradient_threshold(float gradient_threshold) {
  gradient_threshold_ = gradient_threshold;
}

float StructureDensifyRequest::structure_gradient_threshold() const {
  return structure_gradient_threshold_;
}

void StructureDensifyRequest::set_structure_gradient_threshold(float structure_gradient_threshold) {
  structure_gradient_threshold_ = structure_gradient_threshold;
}

float StructureDensifyRequest::split_ratio() const {
  return split_ratio_;
}

void StructureDensifyRequest::set_split_ratio(float split_ratio) {
  split_ratio_ = split_ratio;
}

float StructureDensifyRequest::prune_ratio() const {
  return prune_ratio_;
}

void StructureDensifyRequest::set_prune_ratio(float prune_ratio) {
  prune_ratio_ = prune_ratio;
}

float StructureDensifyRequest::split_power() const {
  return split_power_;
}

void StructureDensifyRequest::set_split_power(float split_power) {
  split_power_ = split_power;
}

int StructureDensifyRequest::max_split_factor() const {
  return max_split_factor_;
}

void StructureDensifyRequest::set_max_split_factor(int max_split_factor) {
  max_split_factor_ = max_split_factor;
}

float StructureDensifyRequest::child_scale_power() const {
  return child_scale_power_;
}

void StructureDensifyRequest::set_child_scale_power(float child_scale_power) {
  child_scale_power_ = child_scale_power;
}

float StructureDensifyRequest::min_opacity() const {
  return min_opacity_;
}

void StructureDensifyRequest::set_min_opacity(float min_opacity) {
  min_opacity_ = min_opacity;
}

float StructureDensifyRequest::opacity_cap() const {
  return opacity_cap_;
}

void StructureDensifyRequest::set_opacity_cap(float opacity_cap) {
  opacity_cap_ = opacity_cap;
}

float StructureDensifyRequest::dense_scale() const {
  return dense_scale_;
}

void StructureDensifyRequest::set_dense_scale(float dense_scale) {
  dense_scale_ = dense_scale;
}

float StructureDensifyRequest::big_scale() const {
  return big_scale_;
}

void StructureDensifyRequest::set_big_scale(float big_scale) {
  big_scale_ = big_scale;
}

std::uint32_t StructureDensifyRequest::seed() const {
  return seed_;
}

void StructureDensifyRequest::set_seed(std::uint32_t seed) {
  seed_ = seed;
}

int StructureDensifyOutcome::gaussian_count() const {
  return gaussian_count_;
}

void StructureDensifyOutcome::set_gaussian_count(int gaussian_count) {
  gaussian_count_ = gaussian_count;
}

int StructureDensifyOutcome::pruned_count() const {
  return pruned_count_;
}

void StructureDensifyOutcome::set_pruned_count(int pruned_count) {
  pruned_count_ = pruned_count;
}

int StructureDensifyOutcome::added_count() const {
  return added_count_;
}

void StructureDensifyOutcome::set_added_count(int added_count) {
  added_count_ = added_count;
}

int StructureDensifyOutcome::grown_count() const {
  return grown_count_;
}

void StructureDensifyOutcome::set_grown_count(int grown_count) {
  grown_count_ = grown_count;
}

int StructureDensifyOutcome::requested_added_count() const {
  return requested_added_count_;
}

void StructureDensifyOutcome::set_requested_added_count(int requested_added_count) {
  requested_added_count_ = requested_added_count;
}

}  // namespace phase::core::ports
