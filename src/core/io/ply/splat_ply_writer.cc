#include "core/io/ply/splat_ply_writer.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>

#include "domain/splat/gaussian_set.h"
#include "wrapped_external/tinyply_include.h"

namespace phase::core::io {

bool SplatPlyWriter::Run(const domain::splat::GaussianSet& gaussians,
                         const std::filesystem::path& path) {
  static_assert(std::endian::native == std::endian::little);
  if (!gaussians.IsValid() || gaussians.size() == 0) {
    return false;
  }
  const std::size_t count = static_cast<std::size_t>(gaussians.size());
  const std::vector<float> zeros(count, 0.0f);

  std::ofstream stream(path, std::ios::binary | std::ios::trunc);
  if (!stream) {
    return false;
  }
  try {
    tinyply::PlyFile file;
    for (const auto& [name, values] : Columns(gaussians, zeros.data())) {
      file.add_properties_to_element("vertex", {name}, tinyply::Type::FLOAT32, count,
                                     reinterpret_cast<const std::uint8_t*>(values),
                                     tinyply::Type::INVALID, 0);
    }
    file.write(stream, true);
  } catch (const std::exception&) {
    return false;
  }
  stream.close();
  return static_cast<bool>(stream);
}

std::vector<std::pair<std::string, const float*>> SplatPlyWriter::Columns(
    const domain::splat::GaussianSet& gaussians, const float* zeros) {
  const int rest_per_channel = (gaussians.sh_degree() + 1) * (gaussians.sh_degree() + 1) - 1;
  const Eigen::MatrixXf& positions = gaussians.positions();
  const Eigen::MatrixXf& log_scales = gaussians.log_scales();
  const Eigen::MatrixXf& rotations = gaussians.rotations();
  const Eigen::MatrixXf& sh_coefficients = gaussians.sh_coefficients();
  std::vector<std::pair<std::string, const float*>> columns;
  const char* const axes[] = {"x", "y", "z"};
  for (int axis = 0; axis < 3; ++axis) {
    columns.emplace_back(axes[axis], positions.col(axis).data());
  }
  for (const auto* name : {"nx", "ny", "nz"}) {
    columns.emplace_back(name, zeros);
  }
  for (int channel = 0; channel < 3; ++channel) {
    columns.emplace_back("f_dc_" + std::to_string(channel), sh_coefficients.col(channel).data());
  }
  for (int channel = 0; channel < 3; ++channel) {
    for (int rest = 0; rest < rest_per_channel; ++rest) {
      columns.emplace_back("f_rest_" + std::to_string(channel * rest_per_channel + rest),
                           sh_coefficients.col((rest + 1) * 3 + channel).data());
    }
  }
  columns.emplace_back("opacity", gaussians.logit_opacities().data());
  for (int axis = 0; axis < 3; ++axis) {
    columns.emplace_back("scale_" + std::to_string(axis), log_scales.col(axis).data());
  }
  for (int component = 0; component < domain::splat::GaussianSet::kRotationColumnCount_;
       ++component) {
    columns.emplace_back("rot_" + std::to_string(component), rotations.col(component).data());
  }
  return columns;
}

}  // namespace phase::core::io
