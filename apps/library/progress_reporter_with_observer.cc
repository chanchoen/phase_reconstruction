#include "apps/library/progress_reporter_with_observer.h"

namespace phase::apps::library {

ProgressReporterWithObserver::ProgressReporterWithObserver(ReconstructionObserver& observer,
                                                           ReconstructionStage stage)
    : observer_(observer), stage_(stage) {}

void ProgressReporterWithObserver::Report(float fraction) {
  observer_.OnProgress(stage_, fraction);
}

}  // namespace phase::apps::library
