#include "infrastructure/splat/training/splat_contribution_label_calculator.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

namespace phase::infrastructure::splat {

SplatContributionLabelSlots SplatContributionLabelCalculator::CalculateSlots(
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image) {
  const std::size_t plane_size = static_cast<std::size_t>(label_image.size());
  SplatContributionLabelSlots slots;
  slots.labels().assign(label_image.data(), label_image.data() + plane_size);
  std::sort(slots.labels().begin(), slots.labels().end());
  slots.labels().erase(std::unique(slots.labels().begin(), slots.labels().end()),
                       slots.labels().end());
  slots.pixel_slots().resize(plane_size);
  for (std::size_t pixel = 0; pixel < plane_size; ++pixel) {
    slots.pixel_slots()[pixel] = static_cast<std::int32_t>(
        std::lower_bound(slots.labels().begin(), slots.labels().end(), label_image.data()[pixel]) -
        slots.labels().begin());
  }
  return slots;
}

std::size_t SplatContributionLabelCalculator::CalculateChunkSlotCount(
    std::size_t label_count, std::size_t weight_budget, std::size_t counter_bytes_per_slot) {
  return std::max<std::size_t>(1, std::min(label_count, weight_budget / counter_bytes_per_slot));
}

void SplatContributionLabelCalculator::AccumulateWeights(
    const std::vector<std::uint32_t>& counters, const std::vector<std::int32_t>& sorted_indices,
    const std::vector<std::uint32_t>& labels, const SplatContributionLabelChunk& chunk,
    domain::splat::SplatContributions* result) {
  std::vector<std::map<std::uint32_t, float>>& label_weights = result->label_weights();
  Eigen::VectorXf& total_weight = result->total_weight();
  const Eigen::Index gaussian_count = total_weight.size();
  for (std::size_t splat = 0; splat < sorted_indices.size(); ++splat) {
    const std::int32_t gaussian = sorted_indices[splat];
    if (gaussian < 0 || gaussian >= gaussian_count) {
      continue;
    }
    for (std::size_t slot = 0; slot < chunk.slot_count(); ++slot) {
      const std::size_t counter = 2 * (splat * chunk.slot_count() + slot);
      const std::uint64_t fixed =
          (static_cast<std::uint64_t>(counters[counter + 1]) << 32) | counters[counter];
      if (fixed == 0) {
        continue;
      }
      const float weight = static_cast<float>(static_cast<double>(fixed) / kWeightScale_);
      label_weights[static_cast<std::size_t>(gaussian)][labels[chunk.first_slot() + slot]] +=
          weight;
      total_weight(gaussian) += weight;
    }
  }
}

std::size_t SplatContributionLabelChunk::first_slot() const {
  return first_slot_;
}

void SplatContributionLabelChunk::set_first_slot(std::size_t first_slot) {
  first_slot_ = first_slot;
}

std::size_t SplatContributionLabelChunk::slot_count() const {
  return slot_count_;
}

void SplatContributionLabelChunk::set_slot_count(std::size_t slot_count) {
  slot_count_ = slot_count;
}

const std::vector<std::uint32_t>& SplatContributionLabelSlots::labels() const {
  return labels_;
}

std::vector<std::uint32_t>& SplatContributionLabelSlots::labels() {
  return labels_;
}

void SplatContributionLabelSlots::set_labels(const std::vector<std::uint32_t>& labels) {
  labels_ = labels;
}

const std::vector<std::int32_t>& SplatContributionLabelSlots::pixel_slots() const {
  return pixel_slots_;
}

std::vector<std::int32_t>& SplatContributionLabelSlots::pixel_slots() {
  return pixel_slots_;
}

void SplatContributionLabelSlots::set_pixel_slots(const std::vector<std::int32_t>& pixel_slots) {
  pixel_slots_ = pixel_slots;
}

}  // namespace phase::infrastructure::splat
