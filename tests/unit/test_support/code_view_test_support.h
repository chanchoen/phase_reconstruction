#ifndef TEST_UNIT_TEST_SUPPORT_CODE_VIEW_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_CODE_VIEW_TEST_SUPPORT_H_

#include <memory>

#include "core/geometry/image/rendered_image_byte_converter.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image.h"

namespace phase::test_support {
inline domain::frame::ViewImage MakeCodeImage(const domain::frame::RenderedImage& target) {
  domain::frame::ViewImage image;
  const std::shared_ptr<const domain::frame::RgbImage> codes =
      std::make_shared<const domain::frame::RgbImage>(
          core::geometry::RenderedImageByteConverter::Run(target));
  image.set_width(codes->width());
  image.set_height(codes->height());
  image.set_codes(codes);
  return image;
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_CODE_VIEW_TEST_SUPPORT_H_
