#ifndef DOMAIN_FRAME_SOURCE_FRAME_H_
#define DOMAIN_FRAME_SOURCE_FRAME_H_

#include <filesystem>
#include <memory>

#include "domain/frame/rgb_image.h"

namespace phase::domain::frame {

class SourceFrame {
 public:
  bool IsValid() const;

  int index() const;
  void set_index(int index);
  double timestamp() const;
  void set_timestamp(double timestamp);
  const std::shared_ptr<const RgbImage>& image() const;
  void set_image(std::shared_ptr<const RgbImage> image);
  int source_width() const;
  void set_source_width(int source_width);
  int source_height() const;
  void set_source_height(int source_height);
  const std::filesystem::path& source_path() const;
  void set_source_path(const std::filesystem::path& source_path);

 private:
  int index_ = 0;
  double timestamp_ = 0.0;
  std::shared_ptr<const RgbImage> image_;
  int source_width_ = 0;
  int source_height_ = 0;
  std::filesystem::path source_path_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_SOURCE_FRAME_H_
