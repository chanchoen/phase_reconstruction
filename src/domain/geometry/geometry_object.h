#ifndef DOMAIN_GEOMETRY_GEOMETRY_OBJECT_H_
#define DOMAIN_GEOMETRY_GEOMETRY_OBJECT_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::geometry {

class GeometryObject {
 public:
  virtual ~GeometryObject() = default;

  virtual Eigen::Index size() const = 0;
  virtual bool IsValid() const = 0;

  bool empty() const;

 protected:
  GeometryObject() = default;
  GeometryObject(const GeometryObject&) = default;
  GeometryObject& operator=(const GeometryObject&) = default;
  GeometryObject(GeometryObject&&) = default;
  GeometryObject& operator=(GeometryObject&&) = default;
};

}  // namespace phase::domain::geometry

#endif  // DOMAIN_GEOMETRY_GEOMETRY_OBJECT_H_
