#ifndef CORE_PORTS_RECONSTRUCTION_PHOTOMETRIC_LOSS_CALCULATOR_H_
#define CORE_PORTS_RECONSTRUCTION_PHOTOMETRIC_LOSS_CALCULATOR_H_

#include <string>

#include "domain/frame/photometric_loss.h"
#include "domain/frame/rendered_image.h"

namespace phase::core::ports {
class PhotometricLossCalculator {
 public:
  virtual ~PhotometricLossCalculator() = default;

  virtual std::string backend_name() const = 0;

  virtual domain::frame::PhotometricLoss Run(const domain::frame::RenderedImage& rendered,
                                             const domain::frame::RenderedImage& target) = 0;

 protected:
  PhotometricLossCalculator() = default;
  PhotometricLossCalculator(const PhotometricLossCalculator&) = default;
  PhotometricLossCalculator& operator=(const PhotometricLossCalculator&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_PHOTOMETRIC_LOSS_CALCULATOR_H_
