#include "apps/library/image_sequence_source_frame_converter.h"

#include <memory>
#include <utility>

#include "core/geometry/image/rgb_image_downsample_calculator_with_area_average.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/stored_image_size_policy.h"

namespace phase::apps::library {

std::optional<domain::frame::SourceFrame> ImageSequenceSourceFrameConverter::Run(
    const ImageSequence& images, std::size_t index) {
  std::optional<DecodedImage> decoded = DecodeWithoutThrowing(images, index);
  if (!decoded.has_value()) {
    return std::nullopt;
  }
  std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
  image->set_width(decoded->width());
  image->set_height(decoded->height());
  image->pixels() = std::move(decoded->pixels());
  if (!image->IsValid()) {
    return std::nullopt;
  }
  domain::frame::SourceFrame frame;
  frame.set_index(static_cast<int>(index));
  frame.set_source_width(image->width());
  frame.set_source_height(image->height());
  frame.set_image(core::geometry::RgbImageDownsampleCalculatorWithAreaAverage::Run(
      std::move(image), domain::frame::StoredImageSizePolicy::kMaxLongSide_));
  return frame;
}

std::optional<DecodedImage> ImageSequenceSourceFrameConverter::DecodeWithoutThrowing(
    const ImageSequence& images, std::size_t index) {
  try {
    return images.Decode(index);
  } catch (...) {
    return std::nullopt;
  }
}

}  // namespace phase::apps::library
