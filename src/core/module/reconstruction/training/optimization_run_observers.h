#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_RUN_OBSERVERS_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_RUN_OBSERVERS_H_

#include <memory>
#include <stop_token>

#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/optimization_progress_reporter.h"

namespace phase::core::module {

class OptimizationRunObservers {
 public:
  const std::stop_token& stop_token() const;
  void set_stop_token(const std::stop_token& stop_token);
  const std::shared_ptr<ports::ProgressReporter>& progress_reporter() const;
  void set_progress_reporter(std::shared_ptr<ports::ProgressReporter> progress_reporter);
  ports::OptimizationProgressReporter* iteration_reporter() const;
  void set_iteration_reporter(ports::OptimizationProgressReporter* iteration_reporter);

 private:
  std::stop_token stop_token_;
  std::shared_ptr<ports::ProgressReporter> progress_reporter_;
  ports::OptimizationProgressReporter* iteration_reporter_ = nullptr;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_RUN_OBSERVERS_H_
