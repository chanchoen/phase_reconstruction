#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_CONTRIBUTION_LABEL_CALCULATOR_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_CONTRIBUTION_LABEL_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/splat_contributions.h"

namespace phase::infrastructure::splat {

class SplatContributionLabelSlots {
 public:
  const std::vector<std::uint32_t>& labels() const;
  std::vector<std::uint32_t>& labels();
  void set_labels(const std::vector<std::uint32_t>& labels);
  const std::vector<std::int32_t>& pixel_slots() const;
  std::vector<std::int32_t>& pixel_slots();
  void set_pixel_slots(const std::vector<std::int32_t>& pixel_slots);

 private:
  std::vector<std::uint32_t> labels_;
  std::vector<std::int32_t> pixel_slots_;
};

class SplatContributionLabelChunk {
 public:
  std::size_t first_slot() const;
  void set_first_slot(std::size_t first_slot);
  std::size_t slot_count() const;
  void set_slot_count(std::size_t slot_count);

 private:
  std::size_t first_slot_ = 0;
  std::size_t slot_count_ = 0;
};

class SplatContributionLabelCalculator {
 public:
  static constexpr double kWeightScale_ = 16777216.0;

  static SplatContributionLabelSlots CalculateSlots(
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image);

  static std::size_t CalculateChunkSlotCount(std::size_t label_count, std::size_t weight_budget,
                                             std::size_t counter_bytes_per_slot);

  static void AccumulateWeights(const std::vector<std::uint32_t>& counters,
                                const std::vector<std::int32_t>& sorted_indices,
                                const std::vector<std::uint32_t>& labels,
                                const SplatContributionLabelChunk& chunk,
                                domain::splat::SplatContributions* result);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_CONTRIBUTION_LABEL_CALCULATOR_H_
