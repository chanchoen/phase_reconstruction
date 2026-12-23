#ifndef CORE_GEOMETRY_OPTIMIZATION_STRUCTURE_DENSIFICATION_SCHEDULE_CALCULATOR_H_
#define CORE_GEOMETRY_OPTIMIZATION_STRUCTURE_DENSIFICATION_SCHEDULE_CALCULATOR_H_

#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

class StructureDensificationEvents {
 public:
  bool collects_gradients() const;
  void set_collects_gradients(bool collects_gradients);
  bool scores_structure() const;
  void set_scores_structure(bool scores_structure);
  bool densifies() const;
  void set_densifies(bool densifies);
  bool is_structure_tick() const;
  void set_is_structure_tick(bool is_structure_tick);
  bool resets_opacity() const;
  void set_resets_opacity(bool resets_opacity);
  bool prunes_big_splats() const;
  void set_prunes_big_splats(bool prunes_big_splats);
  bool collects_removal_cost() const;
  void set_collects_removal_cost(bool collects_removal_cost);
  bool prunes_by_removal_cost() const;
  void set_prunes_by_removal_cost(bool prunes_by_removal_cost);
  bool updates_smoothing_filter() const;
  void set_updates_smoothing_filter(bool updates_smoothing_filter);

 private:
  bool collects_gradients_ = false;
  bool scores_structure_ = false;
  bool densifies_ = false;
  bool is_structure_tick_ = false;
  bool resets_opacity_ = false;
  bool prunes_big_splats_ = false;
  bool collects_removal_cost_ = false;
  bool prunes_by_removal_cost_ = false;
  bool updates_smoothing_filter_ = false;
};

class StructureDensificationScheduleCalculator {
 public:
  static StructureDensificationEvents Run(const domain::splat::OptimizationSettings& settings,
                                          int iteration);

  static int ScaleSteps(const domain::splat::OptimizationSettings& settings, int steps,
                        int minimum);

  static constexpr int kReferenceIterations_ = 3000;

 private:
  static constexpr int kDensifyFrom_ = 100;
  static constexpr int kDensifyTo_ = 1900;
  static constexpr int kDensifyEvery_ = 100;
  static constexpr int kStructureEvery_ = 500;
  static constexpr int kScoreEvery_ = 10;
  static constexpr int kOpacityResetEvery_ = 1200;
  static constexpr int kRemovalCostFrom_ = 1900;
  static constexpr int kRemovalCostTo_ = 2100;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_STRUCTURE_DENSIFICATION_SCHEDULE_CALCULATOR_H_
