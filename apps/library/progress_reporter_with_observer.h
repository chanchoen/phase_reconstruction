#ifndef APPS_LIBRARY_PROGRESS_REPORTER_WITH_OBSERVER_H_
#define APPS_LIBRARY_PROGRESS_REPORTER_WITH_OBSERVER_H_

#include "core/ports/common/progress_reporter.h"
#include "phase/reconstruction_observer.h"

namespace phase::apps::library {

class ProgressReporterWithObserver final : public core::ports::ProgressReporter {
 public:
  ProgressReporterWithObserver(ReconstructionObserver& observer, ReconstructionStage stage);

  void Report(float fraction) override;

 private:
  ReconstructionObserver& observer_;
  ReconstructionStage stage_;
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_PROGRESS_REPORTER_WITH_OBSERVER_H_
