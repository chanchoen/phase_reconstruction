#ifndef CORE_GEOMETRY_TRANSFORM_ROTATION_CONVERTER_H_
#define CORE_GEOMETRY_TRANSFORM_ROTATION_CONVERTER_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/rigid_transform.h"

namespace phase::core::geometry {

class RotationConverter {
 public:
  static Eigen::Matrix3d ToMatrix(const Eigen::Vector4d& quaternion_wxyz);
  static Eigen::Matrix3f ToMatrix(const Eigen::Vector4f& quaternion_wxyz);
  static Eigen::Vector4d ToQuaternion(const Eigen::Matrix3d& rotation);
  static Eigen::Vector4f ToQuaternion(const Eigen::Matrix3f& rotation);
  static Eigen::Quaternionf ToUnitQuaternion(const Eigen::Vector4f& quaternion_wxyz);
  static Eigen::Vector4f ToQuaternionWithEitherSign(const Eigen::Matrix3f& rotation);
  static Eigen::Vector4f Multiply(const Eigen::Vector4f& outer, const Eigen::Vector4f& inner);
  static Eigen::Vector4f Normalize(const Eigen::Vector4f& quaternion_wxyz);
  static Eigen::Vector3f Rotate(const Eigen::Vector4f& unit_quaternion_wxyz,
                                const Eigen::Vector3f& point);

  static domain::geometry::RigidTransform Compose(const domain::geometry::RigidTransform& outer,
                                                  const domain::geometry::RigidTransform& inner);
  static domain::geometry::RigidTransform Inverse(
      const domain::geometry::RigidTransform& transform);
  static Eigen::Matrix4f ToMatrix(const domain::geometry::RigidTransform& transform);
  static domain::geometry::RigidTransform ToRigidTransform(const Eigen::Matrix4d& transform);

 private:
  static constexpr double kMinimumSquaredNorm_ = 1e-20;
  static constexpr float kMinimumNorm_ = 1e-8f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_TRANSFORM_ROTATION_CONVERTER_H_
