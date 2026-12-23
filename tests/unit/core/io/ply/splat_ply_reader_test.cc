#include "core/io/ply/splat_ply_reader.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "core/io/ply/splat_io_test_support.h"
#include "core/io/ply/splat_ply_writer.h"

namespace phase::core::io {

using domain::splat::GaussianSet;
using test_support::GenerateSyntheticGaussianSet;
using test_support::ScopedTempDirectory;

struct TestPlyColumn {
  std::string type;
  std::string name;
  std::vector<double> values;
};

static void AppendValue(const std::string& type, double value, std::string* bytes) {
  if (type == "float") {
    const float typed = static_cast<float>(value);
    bytes->append(reinterpret_cast<const char*>(&typed), sizeof(typed));
  } else if (type == "double") {
    bytes->append(reinterpret_cast<const char*>(&value), sizeof(value));
  } else if (type == "uchar") {
    const std::uint8_t typed = static_cast<std::uint8_t>(value);
    bytes->append(reinterpret_cast<const char*>(&typed), sizeof(typed));
  } else if (type == "int") {
    const std::int32_t typed = static_cast<std::int32_t>(value);
    bytes->append(reinterpret_cast<const char*>(&typed), sizeof(typed));
  } else {
    FAIL() << "unsupported test type " << type;
  }
}

static void WriteCustomPly(const std::filesystem::path& path,
                           const std::vector<TestPlyColumn>& columns, std::size_t row_count) {
  std::string bytes = "ply\nformat binary_little_endian 1.0\ncomment synthetic\nelement vertex " +
                      std::to_string(row_count) + "\n";
  for (const auto& column : columns) {
    bytes += "property " + column.type + " " + column.name + "\n";
  }
  bytes += "end_header\n";
  for (std::size_t row = 0; row < row_count; ++row) {
    for (const auto& column : columns) {
      AppendValue(column.type, column.values[row], &bytes);
    }
  }
  test_support::WriteAllBytes(path, std::vector<char>(bytes.begin(), bytes.end()));
}

static void AddFloatColumn(const std::string& name, const Eigen::VectorXf& values,
                           std::vector<TestPlyColumn>* columns) {
  TestPlyColumn column{"float", name, {}};
  for (Eigen::Index row = 0; row < values.size(); ++row) {
    column.values.push_back(values(row));
  }
  columns->push_back(column);
}

static std::vector<TestPlyColumn> CanonicalColumns(const GaussianSet& gaussians) {
  const int rest_per_channel = (gaussians.sh_degree() + 1) * (gaussians.sh_degree() + 1) - 1;
  std::vector<TestPlyColumn> columns;
  const char* axes[] = {"x", "y", "z"};
  for (int axis = 0; axis < 3; ++axis) {
    AddFloatColumn(axes[axis], gaussians.positions().col(axis), &columns);
  }
  for (int channel = 0; channel < 3; ++channel) {
    AddFloatColumn("f_dc_" + std::to_string(channel), gaussians.sh_coefficients().col(channel),
                   &columns);
  }
  for (int channel = 0; channel < 3; ++channel) {
    for (int rest = 0; rest < rest_per_channel; ++rest) {
      AddFloatColumn("f_rest_" + std::to_string(channel * rest_per_channel + rest),
                     gaussians.sh_coefficients().col((rest + 1) * 3 + channel), &columns);
    }
  }
  AddFloatColumn("opacity", gaussians.logit_opacities(), &columns);
  for (int axis = 0; axis < 3; ++axis) {
    AddFloatColumn("scale_" + std::to_string(axis), gaussians.log_scales().col(axis), &columns);
  }
  for (int component = 0; component < 4; ++component) {
    AddFloatColumn("rot_" + std::to_string(component), gaussians.rotations().col(component),
                   &columns);
  }
  return columns;
}

static void ExpectBitExact(const GaussianSet& expected, const GaussianSet& actual) {
  ASSERT_EQ(expected.sh_degree(), actual.sh_degree());
  ASSERT_EQ(expected.size(), actual.size());
  EXPECT_TRUE((expected.positions().array() == actual.positions().array()).all());
  EXPECT_TRUE((expected.log_scales().array() == actual.log_scales().array()).all());
  EXPECT_TRUE((expected.rotations().array() == actual.rotations().array()).all());
  EXPECT_TRUE((expected.logit_opacities().array() == actual.logit_opacities().array()).all());
  EXPECT_TRUE((expected.sh_coefficients().array() == actual.sh_coefficients().array()).all());
}

static void RemoveColumn(const std::string& name, std::vector<TestPlyColumn>* columns) {
  columns->erase(
      std::remove_if(columns->begin(), columns->end(),
                     [&name](const TestPlyColumn& column) { return column.name == name; }),
      columns->end());
}

TEST(SplatPlyReader, ReadsAFileWrittenElsewhereBitExact) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "foreign.ply";
  const GaussianSet gaussians = GenerateSyntheticGaussianSet(3, 1, 29u);
  WriteCustomPly(path, CanonicalColumns(gaussians), 3);
  const std::shared_ptr<GaussianSet> read = SplatPlyReader::Run(path);
  ASSERT_NE(read, nullptr);
  ExpectBitExact(gaussians, *read);
}

TEST(SplatPlyReader, ReadsEveryRowOfAFileWithAnOldResidualCountComment) {
  const ScopedTempDirectory directory;
  const GaussianSet gaussians = GenerateSyntheticGaussianSet(3, 0, 31u);
  const std::vector<TestPlyColumn> columns = CanonicalColumns(gaussians);
  for (const auto* count : {"2", "4", "two"}) {
    const std::filesystem::path path = directory.path() / "old_comment.ply";
    std::string bytes = "ply\nformat binary_little_endian 1.0\ncomment phase_residual_count " +
                        std::string(count) + "\nelement vertex 3\n";
    for (const auto& column : columns) {
      bytes += "property float " + column.name + "\n";
    }
    bytes += "end_header\n";
    for (std::size_t row = 0; row < 3; ++row) {
      for (const auto& column : columns) {
        AppendValue(column.type, column.values[row], &bytes);
      }
    }
    test_support::WriteAllBytes(path, std::vector<char>(bytes.begin(), bytes.end()));
    const std::shared_ptr<GaussianSet> read = SplatPlyReader::Run(path);
    ASSERT_NE(read, nullptr) << "count '" << count << "'";
    ExpectBitExact(gaussians, *read);
  }
}

TEST(SplatPlyReader, AcceptsShuffledPropertyOrder) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "shuffled.ply";
  const GaussianSet gaussians = GenerateSyntheticGaussianSet(20, 2, 21u);
  std::vector<TestPlyColumn> columns = CanonicalColumns(gaussians);
  std::shuffle(columns.begin(), columns.end(), std::mt19937(99u));
  WriteCustomPly(path, columns, 20);

  const std::shared_ptr<GaussianSet> read = SplatPlyReader::Run(path);

  ASSERT_NE(read, nullptr);
  ExpectBitExact(gaussians, *read);
}

TEST(SplatPlyReader, SkipsUnknownPropertiesOfAnyScalarType) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "extra.ply";
  const GaussianSet gaussians = GenerateSyntheticGaussianSet(10, 1, 22u);
  std::vector<TestPlyColumn> columns = CanonicalColumns(gaussians);
  columns.insert(columns.begin() + 2,
                 TestPlyColumn{"float", "custom_weight", std::vector<double>(10, 3.5)});
  columns.insert(columns.begin() + 9,
                 TestPlyColumn{"uchar", "label", std::vector<double>(10, 7.0)});
  columns.push_back(TestPlyColumn{"double", "confidence", std::vector<double>(10, 0.25)});
  columns.push_back(TestPlyColumn{"int", "cluster", std::vector<double>(10, -4.0)});
  WriteCustomPly(path, columns, 10);

  const std::shared_ptr<GaussianSet> read = SplatPlyReader::Run(path);

  ASSERT_NE(read, nullptr);
  ExpectBitExact(gaussians, *read);
}

TEST(SplatPlyReader, SkipsFixedSizeElementsBeforeVertex) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "preamble.ply";
  const GaussianSet gaussians = GenerateSyntheticGaussianSet(5, 0, 23u);
  const std::vector<TestPlyColumn> columns = CanonicalColumns(gaussians);
  std::string bytes =
      "ply\nformat binary_little_endian 1.0\nelement camera 2\nproperty float fx\n"
      "property uchar id\nelement vertex 5\n";
  for (const auto& column : columns) {
    bytes += "property float " + column.name + "\n";
  }
  bytes += "end_header\n";
  bytes.append(2 * (sizeof(float) + 1), '\x5a');
  for (std::size_t row = 0; row < 5; ++row) {
    for (const auto& column : columns) {
      AppendValue("float", column.values[row], &bytes);
    }
  }
  test_support::WriteAllBytes(path, std::vector<char>(bytes.begin(), bytes.end()));

  const std::shared_ptr<GaussianSet> read = SplatPlyReader::Run(path);

  ASSERT_NE(read, nullptr);
  ExpectBitExact(gaussians, *read);
}

TEST(SplatPlyReader, ReturnsNullForTruncatedFile) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "truncated.ply";
  ASSERT_TRUE(SplatPlyWriter::Run(GenerateSyntheticGaussianSet(30, 1, 24u), path));
  std::filesystem::resize_file(path, std::filesystem::file_size(path) - 5);

  EXPECT_EQ(SplatPlyReader::Run(path), nullptr);
}

TEST(SplatPlyReader, ReturnsNullForAsciiFormat) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "ascii.ply";
  std::string text =
      "ply\nformat ascii 1.0\nelement vertex 1\n"
      "property float x\nproperty float y\nproperty float z\n"
      "property float f_dc_0\nproperty float f_dc_1\nproperty float f_dc_2\n"
      "property float opacity\nproperty float scale_0\nproperty float scale_1\n"
      "property float scale_2\nproperty float rot_0\nproperty float rot_1\n"
      "property float rot_2\nproperty float rot_3\nend_header\n"
      "0 0 0 0 0 0 0 0 0 0 1 0 0 0\n";
  test_support::WriteAllBytes(path, std::vector<char>(text.begin(), text.end()));

  EXPECT_EQ(SplatPlyReader::Run(path), nullptr);
}

TEST(SplatPlyReader, ReturnsNullForBigEndianFormat) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "big_endian.ply";
  ASSERT_TRUE(SplatPlyWriter::Run(GenerateSyntheticGaussianSet(2, 0, 25u), path));
  std::vector<char> bytes = test_support::ReadAllBytes(path);
  const std::string little = "binary_little_endian";
  const std::string big = "binary_big_endian";
  std::string text(bytes.begin(), bytes.end());
  text.replace(text.find(little), little.size(), big);
  test_support::WriteAllBytes(path, std::vector<char>(text.begin(), text.end()));

  EXPECT_EQ(SplatPlyReader::Run(path), nullptr);
}

TEST(SplatPlyReader, ReturnsNullForUnsupportedRestCount) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "rest_count.ply";
  std::vector<TestPlyColumn> columns = CanonicalColumns(GenerateSyntheticGaussianSet(3, 1, 26u));
  columns.push_back(TestPlyColumn{"float", "f_rest_9", std::vector<double>(3, 0.0)});
  WriteCustomPly(path, columns, 3);

  EXPECT_EQ(SplatPlyReader::Run(path), nullptr);
}

TEST(SplatPlyReader, ReturnsNullForNonContiguousRestIndices) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "rest_gap.ply";
  std::vector<TestPlyColumn> columns = CanonicalColumns(GenerateSyntheticGaussianSet(3, 1, 27u));
  for (auto& column : columns) {
    if (column.name == "f_rest_4") {
      column.name = "f_rest_12";
    }
  }
  WriteCustomPly(path, columns, 3);

  EXPECT_EQ(SplatPlyReader::Run(path), nullptr);
}

TEST(SplatPlyReader, ReturnsNullForMissingRequiredProperty) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "no_rotation.ply";
  std::vector<TestPlyColumn> columns = CanonicalColumns(GenerateSyntheticGaussianSet(3, 0, 28u));
  RemoveColumn("rot_3", &columns);
  WriteCustomPly(path, columns, 3);

  EXPECT_EQ(SplatPlyReader::Run(path), nullptr);
}

TEST(SplatPlyReader, ReturnsNullForDuplicateProperty) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "duplicate.ply";
  std::vector<TestPlyColumn> columns = CanonicalColumns(GenerateSyntheticGaussianSet(3, 0, 29u));
  columns.push_back(columns.front());
  WriteCustomPly(path, columns, 3);

  EXPECT_EQ(SplatPlyReader::Run(path), nullptr);
}

TEST(SplatPlyReader, ReturnsNullForMissingEndHeader) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "no_end.ply";
  const std::string text = "ply\nformat binary_little_endian 1.0\nelement vertex 1\n";
  test_support::WriteAllBytes(path, std::vector<char>(text.begin(), text.end()));

  EXPECT_EQ(SplatPlyReader::Run(path), nullptr);
}

TEST(SplatPlyReader, ReturnsNullForMissingFile) {
  const ScopedTempDirectory directory;

  EXPECT_EQ(SplatPlyReader::Run(directory.path() / "absent.ply"), nullptr);
}

}  // namespace phase::core::io
