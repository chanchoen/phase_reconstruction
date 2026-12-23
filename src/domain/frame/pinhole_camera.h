#ifndef DOMAIN_FRAME_PINHOLE_CAMERA_H_
#define DOMAIN_FRAME_PINHOLE_CAMERA_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::frame {

class PinholeCamera {
 public:
  bool IsValid() const;

  bool operator==(const PinholeCamera& other) const;

  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  float fx() const;
  void set_fx(float fx);
  float fy() const;
  void set_fy(float fy);
  float cx() const;
  void set_cx(float cx);
  float cy() const;
  void set_cy(float cy);
  const Eigen::Matrix3f& rotation_camera_from_world() const;
  Eigen::Matrix3f& rotation_camera_from_world();
  const Eigen::Vector3f& translation_camera_from_world() const;
  Eigen::Vector3f& translation_camera_from_world();

  Eigen::Vector3f CenterInWorld() const;

 private:
  int width_ = 0;
  int height_ = 0;
  float fx_ = 0.0f;
  float fy_ = 0.0f;
  float cx_ = 0.0f;
  float cy_ = 0.0f;
  Eigen::Matrix3f rotation_camera_from_world_ = Eigen::Matrix3f::Identity();
  Eigen::Vector3f translation_camera_from_world_ = Eigen::Vector3f::Zero();
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_PINHOLE_CAMERA_H_
