#ifndef CORE_PORTS_RECONSTRUCTION_OPTIMIZATION_PROGRESS_REPORTER_H_
#define CORE_PORTS_RECONSTRUCTION_OPTIMIZATION_PROGRESS_REPORTER_H_

#include <memory>
#include "core/ports/common/progress_reporter.h"

#include "domain/splat/gaussian_set.h"
#include "domain/splat/iteration_report.h"

namespace phase::core::ports {

class OptimizationProgressReporter : public ProgressReporter {
 public:
  virtual void ReportIteration(const domain::splat::IterationReport& report,
                               int max_iterations) = 0;

  virtual void ReportSnapshot(std::shared_ptr<const domain::splat::GaussianSet>, int) = 0;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_OPTIMIZATION_PROGRESS_REPORTER_H_
