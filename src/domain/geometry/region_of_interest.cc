#include "domain/geometry/region_of_interest.h"

#include <cmath>

namespace phase::domain::geometry {

Eigen::Matrix3f RegionOfInterest::RotationMatrix() const {
  const float norm = rotation_.norm();
  if (!(norm > 0.0f) || !std::isfinite(norm)) {
    return Eigen::Matrix3f::Identity();
  }
  const Eigen::Vector4f q = rotation_ / norm;
  const float w = q(0), x = q(1), y = q(2), z = q(3);
  Eigen::Matrix3f matrix;
  matrix << 1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y), 2 * (x * y + w * z),
      1 - 2 * (x * x + z * z), 2 * (y * z - w * x), 2 * (x * z - w * y), 2 * (y * z + w * x),
      1 - 2 * (x * x + y * y);
  return matrix;
}

bool RegionOfInterest::Contains(const Eigen::Vector3f& point) const {
  const Eigen::Vector3f offset = point - center_;
  if (shape_ == Shape::kSphere) {
    return offset.squaredNorm() <= radius_ * radius_;
  }
  const Eigen::Vector3f local = RotationMatrix().transpose() * offset;
  return std::abs(local.x()) <= half_extents_.x() && std::abs(local.y()) <= half_extents_.y() &&
         std::abs(local.z()) <= half_extents_.z();
}

bool RegionOfInterest::IsValid() const {
  return center_.allFinite() && half_extents_.allFinite() && (half_extents_.array() >= 0).all() &&
         std::isfinite(radius_) && radius_ >= 0.0f && rotation_.allFinite();
}

RegionOfInterest::Shape RegionOfInterest::shape() const {
  return shape_;
}

void RegionOfInterest::set_shape(Shape shape) {
  shape_ = shape;
}

const Eigen::Vector3f& RegionOfInterest::center() const {
  return center_;
}

Eigen::Vector3f& RegionOfInterest::center() {
  return center_;
}

void RegionOfInterest::set_center(const Eigen::Vector3f& center) {
  center_ = center;
}

const Eigen::Vector3f& RegionOfInterest::half_extents() const {
  return half_extents_;
}

Eigen::Vector3f& RegionOfInterest::half_extents() {
  return half_extents_;
}

void RegionOfInterest::set_half_extents(const Eigen::Vector3f& half_extents) {
  half_extents_ = half_extents;
}

float RegionOfInterest::radius() const {
  return radius_;
}

void RegionOfInterest::set_radius(float radius) {
  radius_ = radius;
}

const Eigen::Vector4f& RegionOfInterest::rotation() const {
  return rotation_;
}

Eigen::Vector4f& RegionOfInterest::rotation() {
  return rotation_;
}

void RegionOfInterest::set_rotation(const Eigen::Vector4f& rotation) {
  rotation_ = rotation;
}

}  // namespace phase::domain::geometry
