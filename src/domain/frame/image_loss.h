#ifndef DOMAIN_FRAME_IMAGE_LOSS_H_
#define DOMAIN_FRAME_IMAGE_LOSS_H_

#include "domain/frame/rendered_image.h"

namespace phase::domain::frame {

class ImageLoss {
 public:
  bool IsValid() const;

  double value() const;
  void set_value(double value);
  const RenderedImage& gradient() const;
  RenderedImage& gradient();
  void set_gradient(const RenderedImage& gradient);

 private:
  double value_ = 0.0;
  RenderedImage gradient_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_IMAGE_LOSS_H_
