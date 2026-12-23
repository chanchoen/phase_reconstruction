#ifndef PHASE_IMAGE_SEQUENCE_H_
#define PHASE_IMAGE_SEQUENCE_H_

#include <cstddef>
#include <optional>
#include <string>

#include "phase/decoded_image.h"

namespace phase {

enum class ImageOrder { kInSequence, kAnyOrder };

class ImageSequence {
 public:
  virtual ~ImageSequence() = default;

  virtual std::size_t size() const = 0;
  virtual std::string Name(std::size_t index) const = 0;
  virtual std::optional<DecodedImage> Decode(std::size_t index) const = 0;

 protected:
  ImageSequence() = default;
  ImageSequence(const ImageSequence&) = default;
  ImageSequence& operator=(const ImageSequence&) = default;
};

}  // namespace phase

#endif  // PHASE_IMAGE_SEQUENCE_H_
