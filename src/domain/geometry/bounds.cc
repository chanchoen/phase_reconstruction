#include "domain/geometry/bounds.h"

namespace phase::domain::geometry {

bool Bounds::IsValid() const {
  return min_.allFinite() && max_.allFinite() && (min_.array() <= max_.array()).all();
}

Eigen::Vector3f Bounds::Center() const {
  return 0.5f * (min_ + max_);
}

Eigen::Vector3f Bounds::Extent() const {
  return max_ - min_;
}

float Bounds::Volume() const {
  const Eigen::Vector3f extent = Extent().cwiseMax(0.0f);
  return extent.x() * extent.y() * extent.z();
}

float Bounds::Radius() const {
  return 0.5f * Extent().norm();
}

const Eigen::Vector3f& Bounds::min() const {
  return min_;
}

Eigen::Vector3f& Bounds::min() {
  return min_;
}

void Bounds::set_min(const Eigen::Vector3f& min) {
  min_ = min;
}

const Eigen::Vector3f& Bounds::max() const {
  return max_;
}

Eigen::Vector3f& Bounds::max() {
  return max_;
}

void Bounds::set_max(const Eigen::Vector3f& max) {
  max_ = max;
}

}  // namespace phase::domain::geometry
