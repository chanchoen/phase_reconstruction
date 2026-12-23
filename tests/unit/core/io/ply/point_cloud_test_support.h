#ifndef TEST_UNIT_CORE_IO_PLY_POINT_CLOUD_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_IO_PLY_POINT_CLOUD_TEST_SUPPORT_H_

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "test_support/scoped_temp_directory.h"

namespace phase::core::io::test_support {

using ScopedPointCloudTempDirectory = ::phase::test_support::ScopedTempDirectory;

struct PlyTestProperty {
  std::string type;
  std::string name;
};

enum class PlyTestFaces { kNone, kBefore, kAfter };

class PlyTestWriter {
 public:
  static void Run(const std::filesystem::path& path, const std::string& format,
                  const std::vector<PlyTestProperty>& properties,
                  const std::vector<std::vector<double>>& rows,
                  PlyTestFaces faces = PlyTestFaces::kNone, int face_count = 2) {
    std::ofstream stream(path, std::ios::binary);
    stream << "ply\nformat " << format << " 1.0\ncomment written by the point cloud tests\n";
    const std::string face_header =
        "element face " + std::to_string(face_count) + "\nproperty list uchar int vertex_indices\n";
    if (faces == PlyTestFaces::kBefore) {
      stream << face_header;
    }
    stream << "element vertex " << rows.size() << "\n";
    for (const auto& property : properties) {
      stream << "property " << property.type << " " << property.name << "\n";
    }
    if (faces == PlyTestFaces::kAfter) {
      stream << face_header;
    }
    stream << "end_header\n";
    if (faces == PlyTestFaces::kBefore) {
      WriteFaces(&stream, format, face_count);
    }
    for (const auto& row : rows) {
      if (format == "ascii") {
        std::ostringstream line;
        line.imbue(std::locale::classic());
        line << std::setprecision(17);
        for (std::size_t index = 0; index < row.size(); ++index) {
          line << (index == 0 ? "" : " ");
          if (IsFloat(properties[index].type)) {
            line << row[index];
          } else {
            line << static_cast<long long>(row[index]);
          }
        }
        stream << line.str() << "\n";
      } else {
        for (std::size_t index = 0; index < row.size(); ++index) {
          WriteBinary(&stream, properties[index].type, row[index], format == "binary_big_endian");
        }
      }
    }
    if (faces == PlyTestFaces::kAfter) {
      WriteFaces(&stream, format, face_count);
    }
  }

  static bool IsFloat(const std::string& type) {
    return type == "float" || type == "float32" || type == "double" || type == "float64";
  }

  static void WriteBinary(std::ofstream* stream, const std::string& type, double value,
                          bool is_big_endian) {
    char bytes[8];
    std::size_t size = 0;
    if (type == "float" || type == "float32") {
      size = Store(static_cast<float>(value), bytes);
    } else if (type == "double" || type == "float64") {
      size = Store(value, bytes);
    } else if (type == "char" || type == "int8") {
      size = Store(static_cast<std::int8_t>(value), bytes);
    } else if (type == "uchar" || type == "uint8") {
      size = Store(static_cast<std::uint8_t>(value), bytes);
    } else if (type == "short" || type == "int16") {
      size = Store(static_cast<std::int16_t>(value), bytes);
    } else if (type == "ushort" || type == "uint16") {
      size = Store(static_cast<std::uint16_t>(value), bytes);
    } else if (type == "int" || type == "int32") {
      size = Store(static_cast<std::int32_t>(value), bytes);
    } else if (type == "uint" || type == "uint32") {
      size = Store(static_cast<std::uint32_t>(value), bytes);
    } else {
      ADD_FAILURE() << "PlyTestWriter has no scalar type '" << type << "'";
      return;
    }
    if (is_big_endian) {
      std::reverse(bytes, bytes + size);
    }
    stream->write(bytes, static_cast<std::streamsize>(size));
  }

 private:
  template <typename Scalar>
  static std::size_t Store(Scalar value, char* bytes) {
    std::memcpy(bytes, &value, sizeof(value));
    return sizeof(value);
  }

  static void WriteFaces(std::ofstream* stream, const std::string& format, int face_count) {
    for (int face = 0; face < face_count; ++face) {
      if (format == "ascii") {
        *stream << "3 0 1 2\n";
        continue;
      }
      WriteBinary(stream, "uchar", 3, format == "binary_big_endian");
      for (int corner = 0; corner < 3; ++corner) {
        WriteBinary(stream, "int", corner, format == "binary_big_endian");
      }
    }
  }
};

}  // namespace phase::core::io::test_support

#endif  // TEST_UNIT_CORE_IO_PLY_POINT_CLOUD_TEST_SUPPORT_H_
