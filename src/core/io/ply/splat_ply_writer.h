#ifndef CORE_IO_PLY_SPLAT_PLY_WRITER_H_
#define CORE_IO_PLY_SPLAT_PLY_WRITER_H_

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "domain/splat/gaussian_set.h"

namespace phase::core::io {

class SplatPlyWriter {
 public:
  static bool Run(const domain::splat::GaussianSet& gaussians, const std::filesystem::path& path);

 private:
  static std::vector<std::pair<std::string, const float*>> Columns(
      const domain::splat::GaussianSet& gaussians, const float* zeros);
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_SPLAT_PLY_WRITER_H_
