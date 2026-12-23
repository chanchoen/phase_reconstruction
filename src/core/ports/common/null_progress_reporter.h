#ifndef CORE_PORTS_COMMON_NULL_PROGRESS_REPORTER_H_
#define CORE_PORTS_COMMON_NULL_PROGRESS_REPORTER_H_

#include "core/ports/common/progress_reporter.h"

namespace phase::core::ports {

class NullProgressReporter final : public ProgressReporter {
 public:
  void Report(float) override;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_COMMON_NULL_PROGRESS_REPORTER_H_
