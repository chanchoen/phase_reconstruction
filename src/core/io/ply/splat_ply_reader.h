#ifndef CORE_IO_PLY_SPLAT_PLY_READER_H_
#define CORE_IO_PLY_SPLAT_PLY_READER_H_

#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/io/ply/ply_header_reader.h"
#include "core/io/ply/ply_vertex_reader.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::io {

class SplatPlyReader {
 public:
  static std::shared_ptr<domain::splat::GaussianSet> Run(const std::filesystem::path& path);

 private:
  static std::vector<std::string> PropertyNames(std::size_t rest_count);
  static std::optional<int> ShDegreeForRestCount(std::size_t rest_count);
  static void MoveColumn(PlyColumn* column, Eigen::Index count, float* destination);

  static constexpr std::size_t kPositionSlot_ = 0;
  static constexpr std::size_t kDcSlot_ = 3;
  static constexpr std::size_t kOpacitySlot_ = 6;
  static constexpr std::size_t kScaleSlot_ = 7;
  static constexpr std::size_t kRotationSlot_ = 10;
  static constexpr std::size_t kRestSlot_ = 14;
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_SPLAT_PLY_READER_H_
