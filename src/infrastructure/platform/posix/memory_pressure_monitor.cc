#include "infrastructure/platform/posix/memory_pressure_monitor.h"

#if defined(__APPLE__)
#include <dispatch/dispatch.h>
#endif

namespace phase::infrastructure::platform::posix {

#if defined(__APPLE__)
MemoryPressureMonitor::MemoryPressureMonitor() {
  dispatch_source_t source =
      dispatch_source_create(DISPATCH_SOURCE_TYPE_MEMORYPRESSURE, 0,
                             DISPATCH_MEMORYPRESSURE_NORMAL | DISPATCH_MEMORYPRESSURE_WARN |
                                 DISPATCH_MEMORYPRESSURE_CRITICAL,
                             dispatch_get_global_queue(QOS_CLASS_UTILITY, 0));
  if (source == nullptr) {
    return;
  }
  state_ = new State();
  state_->source = source;
  dispatch_set_context(source, state_);
  dispatch_source_set_event_handler_f(source, &MemoryPressureMonitor::ReceivePressure);
  dispatch_source_set_cancel_handler_f(source, &MemoryPressureMonitor::ReleaseState);
  dispatch_resume(source);
}

MemoryPressureMonitor::~MemoryPressureMonitor() {
  if (state_ == nullptr) {
    return;
  }
  dispatch_source_t source = static_cast<dispatch_source_t>(state_->source);
  dispatch_source_cancel(source);
  dispatch_release(source);
}

void MemoryPressureMonitor::ReceivePressure(void* context) {
  State* state = static_cast<State*>(context);
  const unsigned long flags =
      dispatch_source_get_data(static_cast<dispatch_source_t>(state->source));
  state->level.store(static_cast<int>(CalculatePressure(flags)));
}

domain::capability::MemoryPressure MemoryPressureMonitor::CalculatePressure(unsigned long flags) {
  if ((flags & DISPATCH_MEMORYPRESSURE_CRITICAL) != 0) {
    return domain::capability::MemoryPressure::kCritical;
  }
  if ((flags & DISPATCH_MEMORYPRESSURE_WARN) != 0) {
    return domain::capability::MemoryPressure::kWarning;
  }
  return domain::capability::MemoryPressure::kNormal;
}
#else
MemoryPressureMonitor::MemoryPressureMonitor() = default;

MemoryPressureMonitor::~MemoryPressureMonitor() = default;

void MemoryPressureMonitor::ReceivePressure(void* context) {
  static_cast<void>(context);
}

domain::capability::MemoryPressure MemoryPressureMonitor::CalculatePressure(unsigned long flags) {
  static_cast<void>(flags);
  return domain::capability::MemoryPressure::kNormal;
}
#endif

void MemoryPressureMonitor::ReleaseState(void* context) {
  delete static_cast<State*>(context);
}

domain::capability::MemoryPressure MemoryPressureMonitor::Read() const {
  if (state_ == nullptr) {
    return domain::capability::MemoryPressure::kNormal;
  }
  return static_cast<domain::capability::MemoryPressure>(state_->level.load());
}

}  // namespace phase::infrastructure::platform::posix
