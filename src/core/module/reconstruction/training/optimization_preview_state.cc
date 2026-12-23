#include "core/module/reconstruction/training/optimization_preview_state.h"

namespace phase::core::module {

const std::chrono::steady_clock::time_point& OptimizationPreviewState::last_snapshot_time() const {
  return last_snapshot_time_;
}

void OptimizationPreviewState::set_last_snapshot_time(
    const std::chrono::steady_clock::time_point& last_snapshot_time) {
  last_snapshot_time_ = last_snapshot_time;
}

}  // namespace phase::core::module
