#ifndef DOMAIN_SFM_SPARSE_MAPPING_RESULT_H_
#define DOMAIN_SFM_SPARSE_MAPPING_RESULT_H_

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"

namespace phase::domain::sfm {

enum class SparseMappingFailure {
  kNone,
  kNoConnectedImages,
  kUnwritableModel,
};

class SparseMappingResult {
 public:
  SparseMappingFailure failure() const;
  void set_failure(SparseMappingFailure failure);
  bool is_stopped() const;
  void set_is_stopped(bool is_stopped);
  std::size_t input_image_count() const;
  void set_input_image_count(std::size_t input_image_count);
  const SfmReconstruction& reconstruction() const;
  SfmReconstruction& reconstruction();
  void set_reconstruction(const SfmReconstruction& reconstruction);
  const std::vector<std::pair<std::string, double>>& stage_seconds() const;
  std::vector<std::pair<std::string, double>>& stage_seconds();
  void set_stage_seconds(const std::vector<std::pair<std::string, double>>& stage_seconds);

 private:
  SparseMappingFailure failure_ = SparseMappingFailure::kNone;
  bool is_stopped_ = false;
  std::size_t input_image_count_ = 0;
  SfmReconstruction reconstruction_;
  std::vector<std::pair<std::string, double>> stage_seconds_;
};

}  // namespace phase::domain::sfm

#endif  // DOMAIN_SFM_SPARSE_MAPPING_RESULT_H_
