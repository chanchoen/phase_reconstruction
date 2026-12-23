#ifndef DOMAIN_GEOMETRY_REGION_OF_INTEREST_H_
#define DOMAIN_GEOMETRY_REGION_OF_INTEREST_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::geometry {

class RegionOfInterest {
 public:
  enum class Shape { kBox, kSphere };

  Eigen::Matrix3f RotationMatrix() const;
  bool Contains(const Eigen::Vector3f& point) const;
  bool IsValid() const;

  Shape shape() const;
  void set_shape(Shape shape);
  const Eigen::Vector3f& center() const;
  Eigen::Vector3f& center();
  void set_center(const Eigen::Vector3f& center);
  const Eigen::Vector3f& half_extents() const;
  Eigen::Vector3f& half_extents();
  void set_half_extents(const Eigen::Vector3f& half_extents);
  float radius() const;
  void set_radius(float radius);
  const Eigen::Vector4f& rotation() const;
  Eigen::Vector4f& rotation();
  void set_rotation(const Eigen::Vector4f& rotation);

 private:
  Shape shape_ = Shape::kBox;
  Eigen::Vector3f center_ = Eigen::Vector3f::Zero();
  Eigen::Vector3f half_extents_ = Eigen::Vector3f::Ones();
  float radius_ = 1.0f;
  Eigen::Vector4f rotation_ = Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f);
};

}  // namespace phase::domain::geometry

#endif  // DOMAIN_GEOMETRY_REGION_OF_INTEREST_H_
