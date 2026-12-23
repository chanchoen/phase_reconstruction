#include "core/module/input/keyframe_extractor.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/geometry/image/gray_image_calculator.h"
#include "core/geometry/image/image_downsample_calculator_with_area_average.h"
#include "core/geometry/image/sharpness_calculator_with_laplacian.h"
#include "core/module/input/source_frame_description_converter.h"
#include "domain/frame/rgb_image.h"

namespace phase::core::module {

const geometry::KeyframeSelectionOptions& KeyframeExtractionOptions::selection() const {
  return selection_;
}

geometry::KeyframeSelectionOptions& KeyframeExtractionOptions::selection() {
  return selection_;
}

void KeyframeExtractionOptions::set_selection(const geometry::KeyframeSelectionOptions& selection) {
  selection_ = selection;
}

const std::vector<domain::frame::Keyframe>& KeyframeExtractionResult::keyframes() const {
  return keyframes_;
}

std::vector<domain::frame::Keyframe>& KeyframeExtractionResult::keyframes() {
  return keyframes_;
}

void KeyframeExtractionResult::set_keyframes(
    const std::vector<domain::frame::Keyframe>& keyframes) {
  keyframes_ = keyframes;
}

const std::vector<domain::frame::FrameRecord>& KeyframeExtractionResult::frames() const {
  return frames_;
}

std::vector<domain::frame::FrameRecord>& KeyframeExtractionResult::frames() {
  return frames_;
}

void KeyframeExtractionResult::set_frames(const std::vector<domain::frame::FrameRecord>& frames) {
  frames_ = frames;
}

KeyframeExtractionFailure KeyframeExtractionResult::failure() const {
  return failure_;
}

void KeyframeExtractionResult::set_failure(KeyframeExtractionFailure failure) {
  failure_ = failure;
}

geometry::KeyframeSelectionFailure KeyframeExtractionResult::selection_failure() const {
  return selection_failure_;
}

void KeyframeExtractionResult::set_selection_failure(
    geometry::KeyframeSelectionFailure selection_failure) {
  selection_failure_ = selection_failure;
}

int KeyframeExtractionResult::failure_frame_index() const {
  return failure_frame_index_;
}

void KeyframeExtractionResult::set_failure_frame_index(int failure_frame_index) {
  failure_frame_index_ = failure_frame_index;
}

const std::filesystem::path& KeyframeExtractionResult::failure_path() const {
  return failure_path_;
}

void KeyframeExtractionResult::set_failure_path(const std::filesystem::path& failure_path) {
  failure_path_ = failure_path;
}

KeyframeExtractionResult KeyframeExtractor::Run(ports::VideoFrameStream& stream,
                                                cache::ViewImageCache& view_image_cache,
                                                const KeyframeExtractionOptions& options,
                                                std::stop_token stop_token) {
  KeyframeExtractor extractor(view_image_cache, options);
  while (!extractor.HasFailed()) {
    std::optional<domain::frame::SourceFrame> frame = stream.Next(stop_token);
    if (!frame.has_value() || !extractor.AddFrame(std::move(*frame))) {
      break;
    }
  }
  return extractor.Finish();
}

KeyframeExtractor::KeyframeExtractor(cache::ViewImageCache& view_image_cache,
                                     const KeyframeExtractionOptions& options)
    : view_image_cache_(view_image_cache),
      selector_(options.selection()),
      recent_frame_capacity_(static_cast<std::size_t>(options.selection().sharpness_window())) {
  result_.set_selection_failure(options.selection().Validate());
  if (result_.selection_failure() != geometry::KeyframeSelectionFailure::kNone) {
    Fail(KeyframeExtractionFailure::kInvalidSelectionOptions, 0, {});
  }
}

bool KeyframeExtractor::HasFailed() const {
  return result_.failure() != KeyframeExtractionFailure::kNone;
}

bool KeyframeExtractor::AddFrame(domain::frame::SourceFrame frame) {
  if (frame.image() == nullptr || !frame.image()->IsValid()) {
    return Fail(KeyframeExtractionFailure::kUndecodableFrame, frame.index(), frame.source_path());
  }
  const Eigen::MatrixXf gray = CalculateGrayImage(*frame.image());
  const std::optional<float> sharpness = geometry::SharpnessCalculatorWithLaplacian::Run(gray);
  const std::shared_ptr<Eigen::MatrixXf> thumbnail =
      geometry::ImageDownsampleCalculatorWithAreaAverage::Run(gray, kThumbnailMaxLongSide_);
  if (!sharpness.has_value()) {
    return Fail(KeyframeExtractionFailure::kNonFiniteSharpness, frame.index(), frame.source_path());
  }
  if (thumbnail == nullptr) {
    return Fail(KeyframeExtractionFailure::kInvalidFrame, frame.index(), frame.source_path());
  }
  domain::frame::FrameRecord record;
  record.set_index(frame.index());
  record.set_timestamp(frame.timestamp());
  record.set_sharpness(*sharpness);
  if (reference_thumbnail_.has_value()) {
    const std::optional<float> difference =
        CalculateFrameDifference(*thumbnail, *reference_thumbnail_);
    if (!difference.has_value()) {
      return Fail(KeyframeExtractionFailure::kInvalidFrame, frame.index(), frame.source_path());
    }
    record.set_difference_to_keyframe(*difference);
  }
  result_.frames().push_back(record);
  recent_frames_.push_back({std::move(frame), std::move(*thumbnail)});
  if (recent_frames_.size() > recent_frame_capacity_) {
    recent_frames_.pop_front();
  }
  if (std::optional<domain::frame::FrameRecord> selected = selector_.Run(record)) {
    return AcceptKeyframe(*selected);
  }
  return true;
}

KeyframeExtractionResult KeyframeExtractor::Finish() {
  if (!HasFailed()) {
    if (std::optional<domain::frame::FrameRecord> selected = selector_.Finish()) {
      AcceptKeyframe(*selected);
    }
  }
  recent_frames_.clear();
  return std::move(result_);
}

Eigen::MatrixXf KeyframeExtractor::CalculateGrayImage(const domain::frame::RgbImage& image) {
  const int width = image.width();
  const int height = image.height();
  const std::vector<float> levels = geometry::GrayImageCalculator::Run(image);
  Eigen::MatrixXf gray(height, width);
  const float scale = 1.0f / domain::frame::RgbImage::kMaxCodeValue_;
  for (int row = 0; row < height; ++row) {
    for (int column = 0; column < width; ++column) {
      const std::size_t pixel = static_cast<std::size_t>(row) * static_cast<std::size_t>(width) +
                                static_cast<std::size_t>(column);
      gray(row, column) = std::clamp(levels[pixel] * scale, 0.0f, 1.0f);
    }
  }
  return gray;
}

std::optional<float> KeyframeExtractor::CalculateFrameDifference(const Eigen::MatrixXf& first,
                                                                 const Eigen::MatrixXf& second) {
  if (first.size() == 0 || first.rows() != second.rows() || first.cols() != second.cols()) {
    return std::nullopt;
  }
  if (!first.allFinite() || !second.allFinite()) {
    return std::nullopt;
  }
  const std::shared_ptr<Eigen::MatrixXf> first_downsampled =
      geometry::ImageDownsampleCalculatorWithAreaAverage::Run(first, kThumbnailMaxLongSide_);
  const std::shared_ptr<Eigen::MatrixXf> second_downsampled =
      geometry::ImageDownsampleCalculatorWithAreaAverage::Run(second, kThumbnailMaxLongSide_);
  if (first_downsampled == nullptr || second_downsampled == nullptr) {
    return std::nullopt;
  }
  const Eigen::MatrixXf& first_small = *first_downsampled;
  const Eigen::MatrixXf& second_small = *second_downsampled;
  double sum = 0.0;
  for (Eigen::Index row = 0; row < first_small.rows(); ++row) {
    for (Eigen::Index column = 0; column < first_small.cols(); ++column) {
      sum += std::abs(static_cast<double>(first_small(row, column)) -
                      static_cast<double>(second_small(row, column)));
    }
  }
  const double mean = sum / static_cast<double>(first_small.size());
  return static_cast<float>(std::clamp(mean, 0.0, 1.0));
}

bool KeyframeExtractor::AcceptKeyframe(const domain::frame::FrameRecord& record) {
  for (const auto& buffered : recent_frames_) {
    if (buffered.frame.index() != record.index()) {
      continue;
    }
    std::shared_ptr<const domain::frame::ViewImageSource> stored = view_image_cache_.Adopt(
        buffered.frame.image(), SourceFrameDescriptionConverter::Run(buffered.frame));
    if (stored == nullptr) {
      return Fail(KeyframeExtractionFailure::kKeyframeNotStored, record.index(),
                  buffered.frame.source_path());
    }
    reference_thumbnail_ = buffered.thumbnail;
    domain::frame::Keyframe keyframe;
    keyframe.set_record(record);
    keyframe.set_image_source(std::move(stored));
    result_.keyframes().push_back(std::move(keyframe));
    return true;
  }
  return Fail(KeyframeExtractionFailure::kKeyframeNotBuffered, record.index(), {});
}

bool KeyframeExtractor::Fail(KeyframeExtractionFailure failure, int frame_index,
                             const std::filesystem::path& path) {
  result_.set_failure(failure);
  result_.set_failure_frame_index(frame_index);
  result_.set_failure_path(path);
  return false;
}

}  // namespace phase::core::module
