#ifndef PHASE_DECODED_IMAGE_H_
#define PHASE_DECODED_IMAGE_H_

#include <cstdint>
#include <vector>

namespace phase {

class DecodedImage {
 public:
  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  const std::vector<std::uint8_t>& pixels() const;
  std::vector<std::uint8_t>& pixels();
  void set_pixels(const std::vector<std::uint8_t>& pixels);

 private:
  int width_ = 0;
  int height_ = 0;
  std::vector<std::uint8_t> pixels_;
};

}  // namespace phase

#endif  // PHASE_DECODED_IMAGE_H_
