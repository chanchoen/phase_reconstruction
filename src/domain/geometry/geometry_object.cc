#include "domain/geometry/geometry_object.h"

namespace phase::domain::geometry {

bool GeometryObject::empty() const {
  return size() == 0;
}

}  // namespace phase::domain::geometry
