#include "infrastructure/progress/progress_reporter_with_stream.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace phase::infrastructure::progress {

ProgressReporterWithStream::ProgressReporterWithStream(std::ostream* stream, std::string label,
                                                       int step_percent)
    : stream_(stream),
      label_(std::move(label)),
      step_percent_(std::clamp(step_percent, 1, kMaxPercent_)) {}

void ProgressReporterWithStream::Report(float fraction) {
  if (stream_ == nullptr || !(fraction >= 0.0f)) {
    return;
  }
  const int percent =
      static_cast<int>(std::floor(std::min(fraction, 1.0f) * static_cast<float>(kMaxPercent_)));
  const int step = percent / step_percent_;
  if (step <= printed_step_) {
    return;
  }
  printed_step_ = step;
  *stream_ << label_ << ": " << step * step_percent_ << "%" << std::endl;
}

}  // namespace phase::infrastructure::progress
