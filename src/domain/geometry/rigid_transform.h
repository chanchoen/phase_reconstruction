#ifndef DOMAIN_GEOMETRY_RIGID_TRANSFORM_H_
#define DOMAIN_GEOMETRY_RIGID_TRANSFORM_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::geometry {

class RigidTransform {
 public:
  static RigidTransform Identity();

  bool IsValid() const;

  const Eigen::Vector4f& rotation() const;
  Eigen::Vector4f& rotation();
  const Eigen::Vector3f& translation() const;
  Eigen::Vector3f& translation();

  static constexpr float kUnitTolerance_ = 1e-3f;

 private:
  Eigen::Vector4f rotation_ = Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f);
  Eigen::Vector3f translation_ = Eigen::Vector3f::Zero();
};

}  // namespace phase::domain::geometry

#endif  // DOMAIN_GEOMETRY_RIGID_TRANSFORM_H_
