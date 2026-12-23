#include "core/ports/common/progress_reporter.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace phase::core::ports {

class ProgressReporter::SubProgressReporter final : public ProgressReporter {
 public:
  SubProgressReporter(std::shared_ptr<ProgressReporter> parent, float start_fraction,
                      float end_fraction);

  void Report(float fraction) override;

 private:
  std::shared_ptr<ProgressReporter> parent_;
  float start_fraction_ = 0.0f;
  float end_fraction_ = 1.0f;
};

void ProgressReporter::ReportSteps(std::size_t done, std::size_t total) {
  Report(total == 0 ? 1.0f : static_cast<float>(done) / static_cast<float>(total));
}

ProgressReporter::SubProgressReporter::SubProgressReporter(std::shared_ptr<ProgressReporter> parent,
                                                           float start_fraction, float end_fraction)
    : parent_(std::move(parent)), start_fraction_(start_fraction), end_fraction_(end_fraction) {}

void ProgressReporter::SubProgressReporter::Report(float fraction) {
  const float local_fraction = std::clamp(fraction, 0.0f, 1.0f);
  parent_->Report(start_fraction_ + local_fraction * (end_fraction_ - start_fraction_));
}

std::shared_ptr<ProgressReporter> ProgressReporter::GenerateSubReporter(float start_fraction,
                                                                        float end_fraction) {
  if (!(start_fraction >= 0.0f) || !(start_fraction <= end_fraction) || !(end_fraction <= 1.0f)) {
    throw std::invalid_argument("Sub-progress range must satisfy 0 <= start <= end <= 1.");
  }
  return std::make_shared<SubProgressReporter>(shared_from_this(), start_fraction, end_fraction);
}

}  // namespace phase::core::ports
