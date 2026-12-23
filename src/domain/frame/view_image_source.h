#ifndef DOMAIN_FRAME_VIEW_IMAGE_SOURCE_H_
#define DOMAIN_FRAME_VIEW_IMAGE_SOURCE_H_

#include <cstdint>
#include <filesystem>
#include <memory>

namespace phase::domain::frame {

enum class ViewImageSourceKind { kSavedFile = 1, kStoredImage = 2 };

class ViewImageSource {
 public:
  bool IsValid() const;

  ViewImageSourceKind kind() const;
  void set_kind(ViewImageSourceKind kind);
  const std::filesystem::path& path() const;
  void set_path(const std::filesystem::path& path);
  int decoded_width() const;
  void set_decoded_width(int decoded_width);
  int decoded_height() const;
  void set_decoded_height(int decoded_height);
  std::uint64_t stored_id() const;
  void set_stored_id(std::uint64_t stored_id);
  int orientation() const;
  void set_orientation(int orientation);
  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  const std::shared_ptr<const void>& hold() const;
  void set_hold(std::shared_ptr<const void> hold);

 private:
  ViewImageSourceKind kind_ = ViewImageSourceKind::kStoredImage;
  std::filesystem::path path_;
  int decoded_width_ = 0;
  int decoded_height_ = 0;
  std::uint64_t stored_id_ = 0;
  int orientation_ = 1;
  int width_ = 0;
  int height_ = 0;
  std::shared_ptr<const void> hold_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_VIEW_IMAGE_SOURCE_H_
