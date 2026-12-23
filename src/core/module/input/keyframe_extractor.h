#ifndef CORE_MODULE_INPUT_KEYFRAME_EXTRACTOR_H_
#define CORE_MODULE_INPUT_KEYFRAME_EXTRACTOR_H_

#include <cstddef>
#include <deque>
#include <filesystem>
#include <optional>
#include <stop_token>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/cache/view_image_cache.h"
#include "core/geometry/image/keyframe_selector.h"
#include "core/ports/input/video_frame_stream.h"
#include "domain/frame/frame_record.h"
#include "domain/frame/keyframe.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/source_frame.h"

namespace phase::core::module {

class KeyframeExtractionOptions {
 public:
  const geometry::KeyframeSelectionOptions& selection() const;
  geometry::KeyframeSelectionOptions& selection();
  void set_selection(const geometry::KeyframeSelectionOptions& selection);

 private:
  geometry::KeyframeSelectionOptions selection_;
};

enum class KeyframeExtractionFailure {
  kNone,
  kInvalidSelectionOptions,
  kUndecodableFrame,
  kNonFiniteSharpness,
  kInvalidFrame,
  kKeyframeNotStored,
  kKeyframeNotBuffered,
};

class KeyframeExtractionResult {
 public:
  const std::vector<domain::frame::Keyframe>& keyframes() const;
  std::vector<domain::frame::Keyframe>& keyframes();
  void set_keyframes(const std::vector<domain::frame::Keyframe>& keyframes);
  const std::vector<domain::frame::FrameRecord>& frames() const;
  std::vector<domain::frame::FrameRecord>& frames();
  void set_frames(const std::vector<domain::frame::FrameRecord>& frames);
  KeyframeExtractionFailure failure() const;
  void set_failure(KeyframeExtractionFailure failure);
  geometry::KeyframeSelectionFailure selection_failure() const;
  void set_selection_failure(geometry::KeyframeSelectionFailure selection_failure);
  int failure_frame_index() const;
  void set_failure_frame_index(int failure_frame_index);
  const std::filesystem::path& failure_path() const;
  void set_failure_path(const std::filesystem::path& failure_path);

 private:
  std::vector<domain::frame::Keyframe> keyframes_;
  std::vector<domain::frame::FrameRecord> frames_;
  KeyframeExtractionFailure failure_ = KeyframeExtractionFailure::kNone;
  geometry::KeyframeSelectionFailure selection_failure_ = geometry::KeyframeSelectionFailure::kNone;
  int failure_frame_index_ = 0;
  std::filesystem::path failure_path_;
};

class KeyframeExtractor {
 public:
  static KeyframeExtractionResult Run(ports::VideoFrameStream& stream,
                                      cache::ViewImageCache& view_image_cache,
                                      const KeyframeExtractionOptions& options,
                                      std::stop_token stop_token);

 private:
  struct BufferedFrame {
    domain::frame::SourceFrame frame;
    Eigen::MatrixXf thumbnail;
  };

  KeyframeExtractor(cache::ViewImageCache& view_image_cache,
                    const KeyframeExtractionOptions& options);

  bool HasFailed() const;
  bool AddFrame(domain::frame::SourceFrame frame);
  KeyframeExtractionResult Finish();
  static Eigen::MatrixXf CalculateGrayImage(const domain::frame::RgbImage& image);
  static std::optional<float> CalculateFrameDifference(const Eigen::MatrixXf& first,
                                                       const Eigen::MatrixXf& second);
  bool AcceptKeyframe(const domain::frame::FrameRecord& record);
  bool Fail(KeyframeExtractionFailure failure, int frame_index, const std::filesystem::path& path);

  cache::ViewImageCache& view_image_cache_;
  geometry::KeyframeSelector selector_;
  std::deque<BufferedFrame> recent_frames_;
  std::optional<Eigen::MatrixXf> reference_thumbnail_;
  std::size_t recent_frame_capacity_ = 1;
  KeyframeExtractionResult result_;

  static constexpr int kThumbnailMaxLongSide_ = 160;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_INPUT_KEYFRAME_EXTRACTOR_H_
