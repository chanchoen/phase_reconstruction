#include "core/geometry/image/keyframe_selector.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phase::core::geometry {

KeyframeSelectionFailure KeyframeSelectionOptions::Validate() const {
  if (!std::isfinite(min_difference_) || min_difference_ < 0.0f) {
    return KeyframeSelectionFailure::kMinDifference;
  }
  if (max_interval_ < 1 || sharpness_window_ < 1 || sharpness_history_ < 1) {
    return KeyframeSelectionFailure::kCounts;
  }
  if (!(sharpness_quantile_ >= 0.0f && sharpness_quantile_ <= 1.0f)) {
    return KeyframeSelectionFailure::kSharpnessQuantile;
  }
  if (!std::isfinite(min_relative_sharpness_) || min_relative_sharpness_ < 0.0f) {
    return KeyframeSelectionFailure::kMinRelativeSharpness;
  }
  if (!std::isfinite(min_sharpness_) || min_sharpness_ < 0.0f) {
    return KeyframeSelectionFailure::kMinSharpness;
  }
  return KeyframeSelectionFailure::kNone;
}

KeyframeSelector::KeyframeSelector(const KeyframeSelectionOptions& options) : options_(options) {}

std::optional<domain::frame::FrameRecord> KeyframeSelector::Run(
    const domain::frame::FrameRecord& record) {
  if (options_.Validate() != KeyframeSelectionFailure::kNone ||
      !std::isfinite(record.sharpness()) || !std::isfinite(record.difference_to_keyframe())) {
    return std::nullopt;
  }
  ++position_;
  history_.push_back(record.sharpness());
  if (history_.size() > static_cast<std::size_t>(options_.sharpness_history())) {
    history_.pop_front();
  }
  if (trigger_position_ < 0 && IsTriggered(record)) {
    trigger_position_ = position_;
    window_.clear();
  }
  if (trigger_position_ < 0) {
    return std::nullopt;
  }
  window_.push_back({record, position_});
  if (window_.size() > static_cast<std::size_t>(options_.sharpness_window())) {
    window_.pop_front();
  }
  if (position_ - trigger_position_ + 1 < options_.sharpness_window()) {
    return std::nullopt;
  }
  return Decide();
}

std::optional<domain::frame::FrameRecord> KeyframeSelector::Finish() {
  if (trigger_position_ < 0 || window_.empty()) {
    return std::nullopt;
  }
  return Decide();
}

bool KeyframeSelector::IsTriggered(const domain::frame::FrameRecord& record) const {
  if (keyframe_position_ < 0) {
    return true;
  }
  return record.difference_to_keyframe() >= options_.min_difference() ||
         position_ - keyframe_position_ >= options_.max_interval();
}

std::optional<domain::frame::FrameRecord> KeyframeSelector::Decide() {
  const double threshold = SharpnessThreshold();
  const Candidate* best = nullptr;
  for (const auto& candidate : window_) {
    if (static_cast<double>(candidate.record.sharpness()) < threshold) {
      continue;
    }
    if (best == nullptr || candidate.record.sharpness() >= best->record.sharpness()) {
      best = &candidate;
    }
  }
  if (best == nullptr) {
    return std::nullopt;
  }
  const domain::frame::FrameRecord selected = best->record;
  keyframe_position_ = best->position;
  trigger_position_ = -1;
  window_.clear();
  return selected;
}

double KeyframeSelector::SharpnessThreshold() const {
  std::vector<float> sorted(history_.begin(), history_.end());
  std::sort(sorted.begin(), sorted.end());
  const double location =
      static_cast<double>(options_.sharpness_quantile()) * static_cast<double>(sorted.size() - 1);
  const std::size_t lower = static_cast<std::size_t>(std::floor(location));
  const std::size_t upper = std::min(lower + 1, sorted.size() - 1);
  const double fraction = location - static_cast<double>(lower);
  const double quantile =
      static_cast<double>(sorted[lower]) +
      fraction * (static_cast<double>(sorted[upper]) - static_cast<double>(sorted[lower]));
  return std::max(static_cast<double>(options_.min_sharpness()),
                  static_cast<double>(options_.min_relative_sharpness()) * quantile);
}

float KeyframeSelectionOptions::min_difference() const {
  return min_difference_;
}

void KeyframeSelectionOptions::set_min_difference(float min_difference) {
  min_difference_ = min_difference;
}

int KeyframeSelectionOptions::max_interval() const {
  return max_interval_;
}

void KeyframeSelectionOptions::set_max_interval(int max_interval) {
  max_interval_ = max_interval;
}

int KeyframeSelectionOptions::sharpness_window() const {
  return sharpness_window_;
}

void KeyframeSelectionOptions::set_sharpness_window(int sharpness_window) {
  sharpness_window_ = sharpness_window;
}

int KeyframeSelectionOptions::sharpness_history() const {
  return sharpness_history_;
}

void KeyframeSelectionOptions::set_sharpness_history(int sharpness_history) {
  sharpness_history_ = sharpness_history;
}

float KeyframeSelectionOptions::sharpness_quantile() const {
  return sharpness_quantile_;
}

void KeyframeSelectionOptions::set_sharpness_quantile(float sharpness_quantile) {
  sharpness_quantile_ = sharpness_quantile;
}

float KeyframeSelectionOptions::min_relative_sharpness() const {
  return min_relative_sharpness_;
}

void KeyframeSelectionOptions::set_min_relative_sharpness(float min_relative_sharpness) {
  min_relative_sharpness_ = min_relative_sharpness;
}

float KeyframeSelectionOptions::min_sharpness() const {
  return min_sharpness_;
}

void KeyframeSelectionOptions::set_min_sharpness(float min_sharpness) {
  min_sharpness_ = min_sharpness;
}

}  // namespace phase::core::geometry
