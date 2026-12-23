#include "core/geometry/transform/rotation_converter.h"

#include <cmath>

namespace phase::core::geometry {

Eigen::Matrix3d RotationConverter::ToMatrix(const Eigen::Vector4d& quaternion_wxyz) {
  const double squared_norm = quaternion_wxyz.squaredNorm();
  if (!(squared_norm >= kMinimumSquaredNorm_) || !quaternion_wxyz.allFinite()) {
    return Eigen::Matrix3d::Identity();
  }
  const Eigen::Vector4d unit = quaternion_wxyz / std::sqrt(squared_norm);
  return Eigen::Quaterniond(unit(0), unit(1), unit(2), unit(3)).toRotationMatrix();
}

Eigen::Matrix3f RotationConverter::ToMatrix(const Eigen::Vector4f& quaternion_wxyz) {
  return ToMatrix(Eigen::Vector4d(quaternion_wxyz.cast<double>())).cast<float>();
}

Eigen::Vector4d RotationConverter::ToQuaternion(const Eigen::Matrix3d& rotation) {
  Eigen::Quaterniond quaternion(rotation);
  quaternion.normalize();
  Eigen::Vector4d wxyz(quaternion.w(), quaternion.x(), quaternion.y(), quaternion.z());
  if (wxyz(0) < 0.0) {
    wxyz = -wxyz;
  }
  return wxyz;
}

Eigen::Vector4f RotationConverter::ToQuaternion(const Eigen::Matrix3f& rotation) {
  return ToQuaternion(Eigen::Matrix3d(rotation.cast<double>())).cast<float>();
}

Eigen::Quaternionf RotationConverter::ToUnitQuaternion(const Eigen::Vector4f& quaternion_wxyz) {
  return Eigen::Quaternionf(quaternion_wxyz(0), quaternion_wxyz(1), quaternion_wxyz(2),
                            quaternion_wxyz(3))
      .normalized();
}

Eigen::Vector4f RotationConverter::ToQuaternionWithEitherSign(const Eigen::Matrix3f& rotation) {
  const Eigen::Quaternionf quaternion = Eigen::Quaternionf(rotation).normalized();
  return Eigen::Vector4f(quaternion.w(), quaternion.x(), quaternion.y(), quaternion.z());
}

Eigen::Vector4f RotationConverter::Multiply(const Eigen::Vector4f& outer,
                                            const Eigen::Vector4f& inner) {
  const Eigen::Vector4f& a = outer;
  const Eigen::Vector4f& b = inner;
  return Eigen::Vector4f(a(0) * b(0) - a(1) * b(1) - a(2) * b(2) - a(3) * b(3),
                         a(0) * b(1) + a(1) * b(0) + a(2) * b(3) - a(3) * b(2),
                         a(0) * b(2) - a(1) * b(3) + a(2) * b(0) + a(3) * b(1),
                         a(0) * b(3) + a(1) * b(2) - a(2) * b(1) + a(3) * b(0));
}

Eigen::Vector4f RotationConverter::Normalize(const Eigen::Vector4f& quaternion_wxyz) {
  const float norm = quaternion_wxyz.norm();
  if (norm < kMinimumNorm_) {
    return Eigen::Vector4f(1.0f, 0.0f, 0.0f, 0.0f);
  }
  return quaternion_wxyz / norm;
}

Eigen::Vector3f RotationConverter::Rotate(const Eigen::Vector4f& unit_quaternion_wxyz,
                                          const Eigen::Vector3f& point) {
  const Eigen::Quaternionf rotation(unit_quaternion_wxyz(0), unit_quaternion_wxyz(1),
                                    unit_quaternion_wxyz(2), unit_quaternion_wxyz(3));
  return rotation * point;
}

domain::geometry::RigidTransform RotationConverter::Compose(
    const domain::geometry::RigidTransform& outer, const domain::geometry::RigidTransform& inner) {
  const Eigen::Matrix3f outer_rotation = ToMatrix(outer.rotation());
  domain::geometry::RigidTransform composed;
  composed.rotation() = ToQuaternion(Eigen::Matrix3f(outer_rotation * ToMatrix(inner.rotation())));
  composed.translation() = outer_rotation * inner.translation() + outer.translation();
  return composed;
}

domain::geometry::RigidTransform RotationConverter::Inverse(
    const domain::geometry::RigidTransform& transform) {
  const Eigen::Matrix3f inverse_rotation = ToMatrix(transform.rotation()).transpose();
  domain::geometry::RigidTransform inverse;
  inverse.rotation() = ToQuaternion(inverse_rotation);
  inverse.translation() = -(inverse_rotation * transform.translation());
  return inverse;
}

Eigen::Matrix4f RotationConverter::ToMatrix(const domain::geometry::RigidTransform& transform) {
  Eigen::Matrix4f matrix = Eigen::Matrix4f::Identity();
  matrix.topLeftCorner<3, 3>() = ToMatrix(transform.rotation());
  matrix.topRightCorner<3, 1>() = transform.translation();
  return matrix;
}

domain::geometry::RigidTransform RotationConverter::ToRigidTransform(
    const Eigen::Matrix4d& transform) {
  domain::geometry::RigidTransform rigid;
  rigid.rotation() = ToQuaternion(Eigen::Matrix3d(transform.topLeftCorner<3, 3>())).cast<float>();
  rigid.translation() = transform.topRightCorner<3, 1>().cast<float>();
  return rigid;
}

}  // namespace phase::core::geometry
