#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_PREVIEW_STATE_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_PREVIEW_STATE_H_

#include <chrono>

namespace phase::core::module {

class OptimizationPreviewState {
 public:
  const std::chrono::steady_clock::time_point& last_snapshot_time() const;
  void set_last_snapshot_time(const std::chrono::steady_clock::time_point& last_snapshot_time);

 private:
  std::chrono::steady_clock::time_point last_snapshot_time_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_PREVIEW_STATE_H_
