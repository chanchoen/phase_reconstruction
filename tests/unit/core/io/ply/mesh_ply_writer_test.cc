#include "core/io/ply/mesh_ply_writer.h"

#include <gtest/gtest.h>

#include "core/io/ply/mesh_ply_reader.h"
#include "test_support/colored_tetrahedron_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

TEST(MeshPlyWriterTest, RoundTripsEveryVertexAttributeBitExactly) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "tetrahedron.ply";
  const domain::geometry::Mesh written = test_support::ColoredTetrahedron();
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
  points.points() = test_support::ColoredTetrahedron().points();
  ASSERT_TRUE(MeshPlyWriter::Run(points, path));
  const std::shared_ptr<domain::geometry::Mesh> read = MeshPlyReader::Run(path);
  ASSERT_NE(read, nullptr);
  EXPECT_TRUE(read->indices().empty());
  EXPECT_FALSE(read->has_colors());
  EXPECT_EQ(read->points().rows(), 4);
}

TEST(MeshPlyWriterTest, RejectsInvalidMeshes) {
  const test_support::ScopedTempDirectory directory;
  domain::geometry::Mesh broken = test_support::ColoredTetrahedron();
  broken.colors().conservativeResize(2, 3);
  EXPECT_FALSE(MeshPlyWriter::Run(broken, directory.path() / "broken.ply"));
  EXPECT_FALSE(MeshPlyWriter::Run(domain::geometry::Mesh{}, directory.path() / "empty.ply"));
}

}  // namespace phase::core::io
