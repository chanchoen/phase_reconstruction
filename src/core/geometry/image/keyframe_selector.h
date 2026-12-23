#ifndef CORE_GEOMETRY_IMAGE_KEYFRAME_SELECTOR_H_
#define CORE_GEOMETRY_IMAGE_KEYFRAME_SELECTOR_H_

#include <cstdint>
#include <deque>
#include <optional>

#include "domain/frame/frame_record.h"

namespace phase::core::geometry {

enum class KeyframeSelectionFailure {
  kNone,
  kMinDifference,
  kCounts,
  kSharpnessQuantile,
  kMinRelativeSharpness,
  kMinSharpness,
};

class KeyframeSelectionOptions {
 public:
  KeyframeSelectionFailure Validate() const;

  float min_difference() const;
  void set_min_difference(float min_difference);
  int max_interval() const;
  void set_max_interval(int max_interval);
  int sharpness_window() const;
  void set_sharpness_window(int sharpness_window);
  int sharpness_history() const;
  void set_sharpness_history(int sharpness_history);
  float sharpness_quantile() const;
  void set_sharpness_quantile(float sharpness_quantile);
  float min_relative_sharpness() const;
  void set_min_relative_sharpness(float min_relative_sharpness);
  float min_sharpness() const;
  void set_min_sharpness(float min_sharpness);

 private:
  float min_difference_ = 0.08f;
  int max_interval_ = 30;
  int sharpness_window_ = 5;
  int sharpness_history_ = 60;
  float sharpness_quantile_ = 0.5f;
  float min_relative_sharpness_ = 0.5f;
  float min_sharpness_ = 0.0f;
};

class KeyframeSelector {
 public:
  explicit KeyframeSelector(const KeyframeSelectionOptions& options = {});

  std::optional<domain::frame::FrameRecord> Run(const domain::frame::FrameRecord& record);

  std::optional<domain::frame::FrameRecord> Finish();

 private:
  struct Candidate {
    domain::frame::FrameRecord record;
    std::int64_t position = 0;
  };

  bool IsTriggered(const domain::frame::FrameRecord& record) const;
  std::optional<domain::frame::FrameRecord> Decide();
  double SharpnessThreshold() const;

  KeyframeSelectionOptions options_;
  std::deque<Candidate> window_;
  std::deque<float> history_;
  std::int64_t position_ = -1;
  std::int64_t keyframe_position_ = -1;
  std::int64_t trigger_position_ = -1;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_KEYFRAME_SELECTOR_H_
