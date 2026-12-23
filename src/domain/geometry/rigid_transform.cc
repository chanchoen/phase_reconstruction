#include "domain/geometry/rigid_transform.h"

#include <cmath>

namespace phase::domain::geometry {

RigidTransform RigidTransform::Identity() {
  return RigidTransform{};
}

bool RigidTransform::IsValid() const {
  return rotation_.allFinite() && translation_.allFinite() &&
         std::abs(rotation_.norm() - 1.0f) <= kUnitTolerance_;
}

const Eigen::Vector4f& RigidTransform::rotation() const {
  return rotation_;
}

Eigen::Vector4f& RigidTransform::rotation() {
  return rotation_;
}

const Eigen::Vector3f& RigidTransform::translation() const {
  return translation_;
}

Eigen::Vector3f& RigidTransform::translation() {
  return translation_;
}

}  // namespace phase::domain::geometry
