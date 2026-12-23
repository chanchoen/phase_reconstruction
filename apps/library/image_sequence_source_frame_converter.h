#ifndef APPS_LIBRARY_IMAGE_SEQUENCE_SOURCE_FRAME_CONVERTER_H_
#define APPS_LIBRARY_IMAGE_SEQUENCE_SOURCE_FRAME_CONVERTER_H_

#include <cstddef>
#include <optional>

#include "domain/frame/source_frame.h"
#include "phase/image_sequence.h"

namespace phase::apps::library {

class ImageSequenceSourceFrameConverter {
 public:
  static std::optional<domain::frame::SourceFrame> Run(const ImageSequence& images,
                                                       std::size_t index);

 private:
  static std::optional<DecodedImage> DecodeWithoutThrowing(const ImageSequence& images,
                                                           std::size_t index);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_IMAGE_SEQUENCE_SOURCE_FRAME_CONVERTER_H_
