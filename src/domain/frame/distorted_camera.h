#ifndef DOMAIN_FRAME_DISTORTED_CAMERA_H_
#define DOMAIN_FRAME_DISTORTED_CAMERA_H_

#include "domain/frame/pinhole_camera.h"

namespace phase::domain::frame {

enum class LensDistortionModel { kNone, kRadialTangential, kEquidistantFisheye };

class LensDistortion {
 public:
  LensDistortionModel model() const;
  void set_model(LensDistortionModel model);
  double k1() const;
  void set_k1(double k1);
  double k2() const;
  void set_k2(double k2);
  double k3() const;
  void set_k3(double k3);
  double k4() const;
  void set_k4(double k4);
  double k5() const;
  void set_k5(double k5);
  double k6() const;
  void set_k6(double k6);
  double p1() const;
  void set_p1(double p1);
  double p2() const;
  void set_p2(double p2);

 private:
  LensDistortionModel model_ = LensDistortionModel::kNone;
  double k1_ = 0.0;
  double k2_ = 0.0;
  double k3_ = 0.0;
  double k4_ = 0.0;
  double k5_ = 0.0;
  double k6_ = 0.0;
  double p1_ = 0.0;
  double p2_ = 0.0;
};

class DistortedCamera {
 public:
  const PinholeCamera& pinhole() const;
  PinholeCamera& pinhole();
  void set_pinhole(const PinholeCamera& pinhole);
  const LensDistortion& distortion() const;
  LensDistortion& distortion();
  void set_distortion(const LensDistortion& distortion);

 private:
  PinholeCamera pinhole_;
  LensDistortion distortion_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_DISTORTED_CAMERA_H_
