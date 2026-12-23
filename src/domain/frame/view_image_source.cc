#include "domain/frame/view_image_source.h"

#include <utility>

namespace phase::domain::frame {

bool ViewImageSource::IsValid() const {
  const bool is_named =
      kind_ == ViewImageSourceKind::kStoredImage ? stored_id_ > 0 : !path_.empty();
  return is_named && width_ > 0 && height_ > 0;
}

ViewImageSourceKind ViewImageSource::kind() const {
  return kind_;
}

void ViewImageSource::set_kind(ViewImageSourceKind kind) {
  kind_ = kind;
}

const std::filesystem::path& ViewImageSource::path() const {
  return path_;
}

void ViewImageSource::set_path(const std::filesystem::path& path) {
  path_ = path;
}

int ViewImageSource::decoded_width() const {
  return decoded_width_;
}

void ViewImageSource::set_decoded_width(int decoded_width) {
  decoded_width_ = decoded_width;
}

int ViewImageSource::decoded_height() const {
  return decoded_height_;
}

void ViewImageSource::set_decoded_height(int decoded_height) {
  decoded_height_ = decoded_height;
}

std::uint64_t ViewImageSource::stored_id() const {
  return stored_id_;
}

void ViewImageSource::set_stored_id(std::uint64_t stored_id) {
  stored_id_ = stored_id;
}

int ViewImageSource::orientation() const {
  return orientation_;
}

void ViewImageSource::set_orientation(int orientation) {
  orientation_ = orientation;
}

int ViewImageSource::width() const {
  return width_;
}

void ViewImageSource::set_width(int width) {
  width_ = width;
}

int ViewImageSource::height() const {
  return height_;
}

void ViewImageSource::set_height(int height) {
  height_ = height;
}

const std::shared_ptr<const void>& ViewImageSource::hold() const {
  return hold_;
}

void ViewImageSource::set_hold(std::shared_ptr<const void> hold) {
  hold_ = std::move(hold);
}

}  // namespace phase::domain::frame
