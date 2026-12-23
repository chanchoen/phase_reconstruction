#ifndef TEST_UNIT_TEST_SUPPORT_COLORED_TETRAHEDRON_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_COLORED_TETRAHEDRON_TEST_SUPPORT_H_

#include "domain/geometry/mesh.h"

namespace phase::test_support {

inline domain::geometry::Mesh ColoredTetrahedron() {
  domain::geometry::Mesh mesh;
  mesh.points().resize(4, 3);
  mesh.points() << 0.0f, 0.0f, 0.0f, 1.25f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.1f;
  mesh.indices() = {0, 2, 1, 0, 1, 3, 0, 3, 2, 1, 2, 3};
  mesh.normals().resize(4, 3);
  mesh.normals() << 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f;
  mesh.colors().resize(4, 3);
  mesh.colors() << 255, 0, 0, 0, 255, 0, 0, 0, 255, 17, 34, 51;
  mesh.texture_coordinates().resize(4, 2);
  mesh.texture_coordinates() << 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.5f, 0.25f;
  return mesh;
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_COLORED_TETRAHEDRON_TEST_SUPPORT_H_
