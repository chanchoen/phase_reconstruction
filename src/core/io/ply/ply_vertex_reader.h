#ifndef CORE_IO_PLY_PLY_VERTEX_READER_H_
#define CORE_IO_PLY_PLY_VERTEX_READER_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/io/ply/ply_header_reader.h"

namespace phase::core::io {

class PlyColumn {
 public:
  PlyScalarType type() const;
  void set_type(PlyScalarType type);
  const std::shared_ptr<const std::uint8_t>& bytes() const;
  void set_bytes(std::shared_ptr<const std::uint8_t> bytes);

 private:
  PlyScalarType type_ = PlyScalarType::kFloat32;
  std::shared_ptr<const std::uint8_t> bytes_;
};

class PlyVertexReader {
 public:
  static std::optional<std::vector<PlyColumn>> Run(const std::filesystem::path& path,
                                                   const PlyHeader& header,
                                                   const std::vector<std::string>& property_names);
  static double Value(const PlyColumn& column, std::size_t row);

 private:
  static bool IsReadable(const PlyHeader& header, const std::vector<std::string>& property_names);
  static bool AreCountsWithinFile(const PlyHeader& header, std::uint64_t file_size);
  static std::string TinyplyHeaderText(const PlyHeader& header);
  static const char* FormatName(PlyFormat format);
  static const char* ScalarTypeName(PlyScalarType type);
  static bool IsInteger(PlyScalarType type);

  static constexpr std::uint32_t kSinglePassListHint_ = 1;
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_PLY_VERTEX_READER_H_
