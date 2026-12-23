#include "core/module/reconstruction/training/optimization_run_observers.h"

#include <utility>

namespace phase::core::module {

const std::stop_token& OptimizationRunObservers::stop_token() const {
  return stop_token_;
}

void OptimizationRunObservers::set_stop_token(const std::stop_token& stop_token) {
  stop_token_ = stop_token;
}

const std::shared_ptr<ports::ProgressReporter>& OptimizationRunObservers::progress_reporter()
    const {
  return progress_reporter_;
}

void OptimizationRunObservers::set_progress_reporter(
    std::shared_ptr<ports::ProgressReporter> progress_reporter) {
  progress_reporter_ = std::move(progress_reporter);
}

ports::OptimizationProgressReporter* OptimizationRunObservers::iteration_reporter() const {
  return iteration_reporter_;
}

void OptimizationRunObservers::set_iteration_reporter(
    ports::OptimizationProgressReporter* iteration_reporter) {
  iteration_reporter_ = iteration_reporter;
}

}  // namespace phase::core::module
