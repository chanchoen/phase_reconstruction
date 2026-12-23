#include "core/io/ply/mesh_ply_reader.h"

#include <gtest/gtest.h>

#include <fstream>
#include <string>
#include <vector>

#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

TEST(MeshPlyReaderTest, ReadsAnAsciiMeshAndSplitsQuads) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.WriteText("quad.ply",
                                                         "ply\n"
                                                         "format ascii 1.0\n"
                                                         "element vertex 4\n"
                                                         "property float x\n"
                                                         "property float y\n"
                                                         "property float z\n"
                                                         "property float nx\n"
                                                         "property float ny\n"
                                                         "property float nz\n"
                                                         "property uchar red\n"
                                                         "property uchar green\n"
                                                         "property uchar blue\n"
                                                         "property float s\n"
                                                         "property float t\n"
                                                         "element face 1\n"
                                                         "property list uchar int vertex_indices\n"
                                                         "end_header\n"
                                                         "0 0 0 0 0 1 255 0 0 0 0\n"
                                                         "1 0 0 0 0 1 0 255 0 1 0\n"
                                                         "1 1 0 0 0 1 0 0 255 1 1\n"
                                                         "0 1 0 0 0 1 10 20 30 0 1\n"
                                                         "4 0 1 2 3\n");
  const std::shared_ptr<domain::geometry::Mesh> mesh = MeshPlyReader::Run(path);
  ASSERT_NE(mesh, nullptr);
  EXPECT_TRUE(mesh->IsValid());
  EXPECT_EQ(mesh->points().rows(), 4);
  EXPECT_EQ(mesh->indices(), (std::vector<std::uint32_t>{0, 1, 2, 0, 2, 3}));
  EXPECT_FLOAT_EQ(mesh->points()(2, 1), 1.0f);
  EXPECT_FLOAT_EQ(mesh->normals()(3, 2), 1.0f);
  EXPECT_EQ(mesh->colors()(3, 2), 30);
  EXPECT_FLOAT_EQ(mesh->texture_coordinates()(2, 0), 1.0f);
}

TEST(MeshPlyReaderTest, FansMixedPolygonsOfAnAsciiFile) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.WriteText("mixed.ply",
                                                         "ply\n"
                                                         "format ascii 1.0\n"
                                                         "element vertex 5\n"
                                                         "property float x\n"
                                                         "property float y\n"
                                                         "property float z\n"
                                                         "element face 2\n"
                                                         "property list uchar uint vertex_index\n"
                                                         "end_header\n"
                                                         "0 0 0\n"
                                                         "1 0 0\n"
                                                         "1 1 0\n"
                                                         "0 1 0\n"
                                                         "0 0 1\n"
                                                         "3 0 1 4\n"
                                                         "4 0 1 2 3\n");
  const std::shared_ptr<domain::geometry::Mesh> mesh = MeshPlyReader::Run(path);
  ASSERT_NE(mesh, nullptr);
  EXPECT_EQ(mesh->indices(), (std::vector<std::uint32_t>{0, 1, 4, 0, 1, 2, 0, 2, 3}));
}

TEST(MeshPlyReaderTest, ReadsAPointSetWithoutFaces) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.WriteText("points.ply",
                                                         "ply\n"
                                                         "format ascii 1.0\n"
                                                         "element vertex 2\n"
                                                         "property double x\n"
                                                         "property double y\n"
                                                         "property double z\n"
                                                         "end_header\n"
                                                         "0 0 0\n"
                                                         "1 2 3\n");
  const std::shared_ptr<domain::geometry::Mesh> mesh = MeshPlyReader::Run(path);
  ASSERT_NE(mesh, nullptr);
  EXPECT_EQ(mesh->points().rows(), 2);
  EXPECT_TRUE(mesh->indices().empty());
  EXPECT_FLOAT_EQ(mesh->points()(1, 2), 3.0f);
}

TEST(MeshPlyReaderTest, RejectsOutOfRangeFacesAndMissingPositions) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path out_of_range =
      directory.WriteText("range.ply",
                          "ply\n"
                          "format ascii 1.0\n"
                          "element vertex 3\n"
                          "property float x\n"
                          "property float y\n"
                          "property float z\n"
                          "element face 1\n"
                          "property list uchar int vertex_indices\n"
                          "end_header\n"
                          "0 0 0\n"
                          "1 0 0\n"
                          "0 1 0\n"
                          "3 0 1 7\n");
  EXPECT_EQ(MeshPlyReader::Run(out_of_range), nullptr);
  const std::filesystem::path no_positions = directory.WriteText("values.ply",
                                                                 "ply\n"
                                                                 "format ascii 1.0\n"
                                                                 "element vertex 1\n"
                                                                 "property float value\n"
                                                                 "end_header\n"
                                                                 "1\n");
  EXPECT_EQ(MeshPlyReader::Run(no_positions), nullptr);
  EXPECT_EQ(MeshPlyReader::Run(directory.path() / "missing.ply"), nullptr);
}

}  // namespace phase::core::io
