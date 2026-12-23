#ifndef DOMAIN_FRAME_RGB_IMAGE_H_
#define DOMAIN_FRAME_RGB_IMAGE_H_

#include <cstddef>
#include <cstdint>
#include <vector>

namespace phase::domain::frame {

class RgbImage {
 public:
  bool IsValid() const;

  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  const std::vector<std::uint8_t>& pixels() const;
  std::vector<std::uint8_t>& pixels();
  void set_pixels(const std::vector<std::uint8_t>& pixels);

  static constexpr std::size_t kChannelCount_ = 3;
  static constexpr float kMaxCodeValue_ = 255.0f;

 private:
  int width_ = 0;
  int height_ = 0;
  std::vector<std::uint8_t> pixels_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_RGB_IMAGE_H_
