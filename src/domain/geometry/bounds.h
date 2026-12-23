#ifndef DOMAIN_GEOMETRY_BOUNDS_H_
#define DOMAIN_GEOMETRY_BOUNDS_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::geometry {

class Bounds {
 public:
  bool IsValid() const;
  Eigen::Vector3f Center() const;
  Eigen::Vector3f Extent() const;
  float Volume() const;
  float Radius() const;

  const Eigen::Vector3f& min() const;
  Eigen::Vector3f& min();
  void set_min(const Eigen::Vector3f& min);
  const Eigen::Vector3f& max() const;
  Eigen::Vector3f& max();
  void set_max(const Eigen::Vector3f& max);

 private:
  Eigen::Vector3f min_ = Eigen::Vector3f::Zero();
  Eigen::Vector3f max_ = Eigen::Vector3f::Zero();
};

}  // namespace phase::domain::geometry

#endif  // DOMAIN_GEOMETRY_BOUNDS_H_
