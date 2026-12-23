#include "core/io/ply/mesh_ply_writer.h"

#include <gtest/gtest.h>

#include "core/io/ply/mesh_ply_reader.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

static domain::geometry::Mesh Tetrahedron() {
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

TEST(MeshPlyWriterTest, RoundTripsEveryVertexAttributeBitExactly) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "tetrahedron.ply";
  const domain::geometry::Mesh written = Tetrahedron();
  ASSERT_TRUE(MeshPlyWriter::Run(written, path));
  const std::shared_ptr<domain::geometry::Mesh> read = MeshPlyReader::Run(path);
  ASSERT_NE(read, nullptr);
  EXPECT_EQ(read->indices(), written.indices());
  EXPECT_TRUE((read->points().array() == written.points().array()).all());
  EXPECT_TRUE((read->normals().array() == written.normals().array()).all());
  EXPECT_TRUE((read->texture_coordinates().array() == written.texture_coordinates().array()).all());
  EXPECT_TRUE((read->colors().array() == written.colors().array()).all());
}

TEST(MeshPlyWriterTest, WritesAPointSetWithoutAFaceElement) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "points.ply";
  domain::geometry::Mesh points;
  points.points() = Tetrahedron().points();
  ASSERT_TRUE(MeshPlyWriter::Run(points, path));
  const std::shared_ptr<domain::geometry::Mesh> read = MeshPlyReader::Run(path);
  ASSERT_NE(read, nullptr);
  EXPECT_TRUE(read->indices().empty());
  EXPECT_FALSE(read->has_colors());
  EXPECT_EQ(read->points().rows(), 4);
}

TEST(MeshPlyWriterTest, RejectsInvalidMeshes) {
  const test_support::ScopedTempDirectory directory;
  domain::geometry::Mesh broken = Tetrahedron();
  broken.colors().conservativeResize(2, 3);
  EXPECT_FALSE(MeshPlyWriter::Run(broken, directory.path() / "broken.ply"));
  EXPECT_FALSE(MeshPlyWriter::Run(domain::geometry::Mesh{}, directory.path() / "empty.ply"));
}

}  // namespace phase::core::io
