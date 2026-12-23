#include "core/geometry/optimization/structure_densification_schedule_calculator.h"

#include <algorithm>
#include <cmath>

namespace phase::core::geometry {

bool StructureDensificationEvents::collects_gradients() const {
  return collects_gradients_;
}

void StructureDensificationEvents::set_collects_gradients(bool collects_gradients) {
  collects_gradients_ = collects_gradients;
}

bool StructureDensificationEvents::scores_structure() const {
  return scores_structure_;
}

void StructureDensificationEvents::set_scores_structure(bool scores_structure) {
  scores_structure_ = scores_structure;
}

bool StructureDensificationEvents::densifies() const {
  return densifies_;
}

void StructureDensificationEvents::set_densifies(bool densifies) {
  densifies_ = densifies;
}

bool StructureDensificationEvents::is_structure_tick() const {
  return is_structure_tick_;
}

void StructureDensificationEvents::set_is_structure_tick(bool is_structure_tick) {
  is_structure_tick_ = is_structure_tick;
}

bool StructureDensificationEvents::resets_opacity() const {
  return resets_opacity_;
}

void StructureDensificationEvents::set_resets_opacity(bool resets_opacity) {
  resets_opacity_ = resets_opacity;
}

bool StructureDensificationEvents::prunes_big_splats() const {
  return prunes_big_splats_;
}

void StructureDensificationEvents::set_prunes_big_splats(bool prunes_big_splats) {
  prunes_big_splats_ = prunes_big_splats;
}

bool StructureDensificationEvents::collects_removal_cost() const {
  return collects_removal_cost_;
}

void StructureDensificationEvents::set_collects_removal_cost(bool collects_removal_cost) {
  collects_removal_cost_ = collects_removal_cost;
}

bool StructureDensificationEvents::prunes_by_removal_cost() const {
  return prunes_by_removal_cost_;
}

void StructureDensificationEvents::set_prunes_by_removal_cost(bool prunes_by_removal_cost) {
  prunes_by_removal_cost_ = prunes_by_removal_cost;
}

bool StructureDensificationEvents::updates_smoothing_filter() const {
  return updates_smoothing_filter_;
}

void StructureDensificationEvents::set_updates_smoothing_filter(bool updates_smoothing_filter) {
  updates_smoothing_filter_ = updates_smoothing_filter;
}

StructureDensificationEvents StructureDensificationScheduleCalculator::Run(
    const domain::splat::OptimizationSettings& settings, int iteration) {
  const int step = iteration + 1;
  const int from = ScaleSteps(settings, kDensifyFrom_, 0);
  const int to = ScaleSteps(settings, kDensifyTo_, from);
  const int every = ScaleSteps(settings, kDensifyEvery_, 1);
  const int score_every = ScaleSteps(settings, kScoreEvery_, 1);
  const int reset_every = ScaleSteps(settings, kOpacityResetEvery_, 1);
  StructureDensificationEvents events;
  if (step > to) {
    const int window_from = ScaleSteps(settings, kRemovalCostFrom_, to);
    const int window_to = ScaleSteps(settings, kRemovalCostTo_, window_from + 1);
    const bool prunes_by_removal_cost = step == window_to;
    events.set_collects_removal_cost(step > window_from && step <= window_to);
    events.set_prunes_by_removal_cost(prunes_by_removal_cost);
    events.set_updates_smoothing_filter((step - to) % every == 0 || prunes_by_removal_cost);
    return events;
  }
  const bool resets_opacity = step % reset_every == 0 && step >= from;
  const bool densifies = step > from && (step - from) % every == 0 && !resets_opacity;
  events.set_collects_gradients(true);
  events.set_scores_structure(step % score_every == 0);
  events.set_densifies(densifies);
  events.set_resets_opacity(resets_opacity);
  events.set_prunes_big_splats(step > reset_every);
  const int tick = (step - from) / every;
  const int reference_step = kDensifyFrom_ + tick * kDensifyEvery_;
  events.set_is_structure_tick(densifies && reference_step % kStructureEvery_ == 0);
  events.set_updates_smoothing_filter(densifies);
  return events;
}

int StructureDensificationScheduleCalculator::ScaleSteps(
    const domain::splat::OptimizationSettings& settings, int steps, int minimum) {
  const double ratio =
      static_cast<double>(settings.max_iterations()) / static_cast<double>(kReferenceIterations_);
  return std::max(minimum, static_cast<int>(std::lround(static_cast<double>(steps) * ratio)));
}

}  // namespace phase::core::geometry
