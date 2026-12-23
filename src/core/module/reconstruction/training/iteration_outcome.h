#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_OUTCOME_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_OUTCOME_H_

#include <optional>
#include <string>

#include "core/module/reconstruction/training/scene_optimization_result.h"
#include "domain/splat/iteration_report.h"

namespace phase::core::module {

class IterationOutcome {
 public:
  const std::optional<domain::splat::IterationReport>& report() const;
  std::optional<domain::splat::IterationReport>& report();
  void set_report(const std::optional<domain::splat::IterationReport>& report);
  SceneOptimizationStop stop() const;
  void set_stop(SceneOptimizationStop stop);
  const std::string& stop_message() const;
  void set_stop_message(const std::string& stop_message);
  int kept_iteration_count() const;
  void set_kept_iteration_count(int kept_iteration_count);

 private:
  std::optional<domain::splat::IterationReport> report_;
  SceneOptimizationStop stop_ = SceneOptimizationStop::kCompleted;
  std::string stop_message_;
  int kept_iteration_count_ = 0;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_OUTCOME_H_
