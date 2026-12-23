#include "domain/sfm/sparse_mapping_result.h"

namespace phase::domain::sfm {

SparseMappingFailure SparseMappingResult::failure() const {
  return failure_;
}

void SparseMappingResult::set_failure(SparseMappingFailure failure) {
  failure_ = failure;
}

bool SparseMappingResult::is_stopped() const {
  return is_stopped_;
}

void SparseMappingResult::set_is_stopped(bool is_stopped) {
  is_stopped_ = is_stopped;
}

std::size_t SparseMappingResult::input_image_count() const {
  return input_image_count_;
}

void SparseMappingResult::set_input_image_count(std::size_t input_image_count) {
  input_image_count_ = input_image_count;
}

const SfmReconstruction& SparseMappingResult::reconstruction() const {
  return reconstruction_;
}

SfmReconstruction& SparseMappingResult::reconstruction() {
  return reconstruction_;
}

void SparseMappingResult::set_reconstruction(const SfmReconstruction& reconstruction) {
  reconstruction_ = reconstruction;
}

const std::vector<std::pair<std::string, double>>& SparseMappingResult::stage_seconds() const {
  return stage_seconds_;
}

std::vector<std::pair<std::string, double>>& SparseMappingResult::stage_seconds() {
  return stage_seconds_;
}

void SparseMappingResult::set_stage_seconds(
    const std::vector<std::pair<std::string, double>>& stage_seconds) {
  stage_seconds_ = stage_seconds;
}

}  // namespace phase::domain::sfm
