#include "core/module/reconstruction/training/iteration_outcome.h"

namespace phase::core::module {

const std::optional<domain::splat::IterationReport>& IterationOutcome::report() const {
  return report_;
}

std::optional<domain::splat::IterationReport>& IterationOutcome::report() {
  return report_;
}

void IterationOutcome::set_report(const std::optional<domain::splat::IterationReport>& report) {
  report_ = report;
}

SceneOptimizationStop IterationOutcome::stop() const {
  return stop_;
}

void IterationOutcome::set_stop(SceneOptimizationStop stop) {
  stop_ = stop;
}

const std::string& IterationOutcome::stop_message() const {
  return stop_message_;
}

void IterationOutcome::set_stop_message(const std::string& stop_message) {
  stop_message_ = stop_message;
}

int IterationOutcome::kept_iteration_count() const {
  return kept_iteration_count_;
}

void IterationOutcome::set_kept_iteration_count(int kept_iteration_count) {
  kept_iteration_count_ = kept_iteration_count;
}

}  // namespace phase::core::module
