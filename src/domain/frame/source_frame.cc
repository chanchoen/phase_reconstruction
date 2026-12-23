#include "domain/frame/source_frame.h"

#include <cmath>
#include <utility>

namespace phase::domain::frame {

bool SourceFrame::IsValid() const {
  return index_ >= 0 && std::isfinite(timestamp_) && (image_ == nullptr || image_->IsValid());
}

int SourceFrame::index() const {
  return index_;
}

void SourceFrame::set_index(int index) {
  index_ = index;
}

double SourceFrame::timestamp() const {
  return timestamp_;
}

void SourceFrame::set_timestamp(double timestamp) {
  timestamp_ = timestamp;
}

const std::shared_ptr<const RgbImage>& SourceFrame::image() const {
  return image_;
}

void SourceFrame::set_image(std::shared_ptr<const RgbImage> image) {
  image_ = std::move(image);
}

int SourceFrame::source_width() const {
  return source_width_;
}

void SourceFrame::set_source_width(int source_width) {
  source_width_ = source_width;
}

int SourceFrame::source_height() const {
  return source_height_;
}

void SourceFrame::set_source_height(int source_height) {
  source_height_ = source_height;
}

const std::filesystem::path& SourceFrame::source_path() const {
  return source_path_;
}

void SourceFrame::set_source_path(const std::filesystem::path& source_path) {
  source_path_ = source_path;
}

}  // namespace phase::domain::frame
