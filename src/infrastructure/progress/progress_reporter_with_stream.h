#ifndef INFRASTRUCTURE_PROGRESS_PROGRESS_REPORTER_WITH_STREAM_H_
#define INFRASTRUCTURE_PROGRESS_PROGRESS_REPORTER_WITH_STREAM_H_

#include <ostream>
#include <string>

#include "core/ports/common/progress_reporter.h"

namespace phase::infrastructure::progress {

class ProgressReporterWithStream final : public core::ports::ProgressReporter {
 public:
  static constexpr int kDefaultStepPercent_ = 10;
  ProgressReporterWithStream(std::ostream* stream, std::string label,
                             int step_percent = kDefaultStepPercent_);

  void Report(float fraction) override;

 private:
  std::ostream* stream_ = nullptr;
  std::string label_;
  int step_percent_ = 10;
  int printed_step_ = 0;
  static constexpr int kMaxPercent_ = 100;
};

}  // namespace phase::infrastructure::progress

#endif  // INFRASTRUCTURE_PROGRESS_PROGRESS_REPORTER_WITH_STREAM_H_
