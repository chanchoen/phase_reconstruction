#ifndef DOMAIN_FRAME_PHOTOMETRIC_LOSS_H_
#define DOMAIN_FRAME_PHOTOMETRIC_LOSS_H_

#include "domain/frame/rendered_image.h"

namespace phase::domain::frame {

class PhotometricLoss {
 public:
  bool IsValid() const;

  double value() const;
  void set_value(double value);
  double l1_value() const;
  void set_l1_value(double l1_value);
  double dssim_value() const;
  void set_dssim_value(double dssim_value);
  double mean_squared_error() const;
  void set_mean_squared_error(double mean_squared_error);
  const RenderedImage& gradient() const;
  RenderedImage& gradient();
  void set_gradient(const RenderedImage& gradient);

 private:
  double value_ = 0.0;
  double l1_value_ = 0.0;
  double dssim_value_ = 0.0;
  double mean_squared_error_ = 0.0;
  RenderedImage gradient_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_PHOTOMETRIC_LOSS_H_
