#include "core/io/ply/splat_ply_reader.h"

#include <cstdint>
#include <cstring>
#include <limits>
#include <system_error>

#include "core/io/ply/ply_header_reader.h"
#include "core/io/ply/splat_ply_readability_calculator.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::io {

std::shared_ptr<domain::splat::GaussianSet> SplatPlyReader::Run(const std::filesystem::path& path) {
  std::error_code error;
  const std::uintmax_t file_size = std::filesystem::file_size(path, error);
  if (error) {
    return nullptr;
  }
  const std::optional<PlyHeader> header = PlyHeaderReader::Run(path);
  if (!header || !SplatPlyReadabilityCalculator::Run(*header, file_size)) {
    return nullptr;
  }
  const PlyElement& vertex = *header->FindElement("vertex");
  std::size_t rest_count = 0;
  for (const auto& property : vertex.properties()) {
    rest_count += property.name().starts_with("f_rest_") ? 1 : 0;
  }
  const std::optional<int> sh_degree = ShDegreeForRestCount(rest_count);
  if (!sh_degree ||
      vertex.count() > static_cast<std::uint64_t>(std::numeric_limits<Eigen::Index>::max())) {
    return nullptr;
  }
  std::optional<std::vector<PlyColumn>> columns =
      PlyVertexReader::Run(path, *header, PropertyNames(rest_count));
  if (!columns) {
    return nullptr;
  }

  const Eigen::Index count = static_cast<Eigen::Index>(vertex.count());
  const int rest_per_channel = (*sh_degree + 1) * (*sh_degree + 1) - 1;
  std::shared_ptr<domain::splat::GaussianSet> gaussians =
      std::make_shared<domain::splat::GaussianSet>();
  gaussians->set_sh_degree(*sh_degree);
  Eigen::MatrixXf& positions = gaussians->positions();
  Eigen::MatrixXf& log_scales = gaussians->log_scales();
  Eigen::MatrixXf& rotations = gaussians->rotations();
  Eigen::VectorXf& logit_opacities = gaussians->logit_opacities();
  Eigen::MatrixXf& sh_coefficients = gaussians->sh_coefficients();
  positions.resize(count, 3);
  log_scales.resize(count, 3);
  rotations.resize(count, domain::splat::GaussianSet::kRotationColumnCount_);
  logit_opacities.resize(count);
  sh_coefficients.resize(count, 3 * (rest_per_channel + 1));

  for (int axis = 0; axis < 3; ++axis) {
    const std::size_t offset = static_cast<std::size_t>(axis);
    MoveColumn(&(*columns)[kPositionSlot_ + offset], count, positions.col(axis).data());
    MoveColumn(&(*columns)[kScaleSlot_ + offset], count, log_scales.col(axis).data());
    MoveColumn(&(*columns)[kDcSlot_ + offset], count, sh_coefficients.col(axis).data());
  }
  MoveColumn(&(*columns)[kOpacitySlot_], count, logit_opacities.data());
  for (int component = 0; component < domain::splat::GaussianSet::kRotationColumnCount_;
       ++component) {
    MoveColumn(&(*columns)[kRotationSlot_ + static_cast<std::size_t>(component)], count,
               rotations.col(component).data());
  }
  for (int channel = 0; channel < 3; ++channel) {
    for (int rest = 0; rest < rest_per_channel; ++rest) {
      MoveColumn(
          &(*columns)[kRestSlot_ + static_cast<std::size_t>(channel * rest_per_channel + rest)],
          count, sh_coefficients.col((rest + 1) * 3 + channel).data());
    }
  }

  if (!gaussians->IsValid()) {
    return nullptr;
  }
  return gaussians;
}

std::vector<std::string> SplatPlyReader::PropertyNames(std::size_t rest_count) {
  std::vector<std::string> names = {"x",      "y",       "z",       "f_dc_0",  "f_dc_1",
                                    "f_dc_2", "opacity", "scale_0", "scale_1", "scale_2",
                                    "rot_0",  "rot_1",   "rot_2",   "rot_3"};
  for (std::size_t rest = 0; rest < rest_count; ++rest) {
    names.push_back("f_rest_" + std::to_string(rest));
  }
  return names;
}

std::optional<int> SplatPlyReader::ShDegreeForRestCount(std::size_t rest_count) {
  for (int degree = 0; degree <= 3; ++degree) {
    if (rest_count == static_cast<std::size_t>(3 * ((degree + 1) * (degree + 1) - 1))) {
      return degree;
    }
  }
  return std::nullopt;
}

void SplatPlyReader::MoveColumn(PlyColumn* column, Eigen::Index count, float* destination) {
  const std::size_t rows = static_cast<std::size_t>(count);
  if (column->type() == PlyScalarType::kFloat32) {
    std::memcpy(destination, column->bytes().get(), rows * sizeof(float));
  } else {
    for (std::size_t row = 0; row < rows; ++row) {
      destination[row] = static_cast<float>(PlyVertexReader::Value(*column, row));
    }
  }
  column->set_bytes(nullptr);
}

}  // namespace phase::core::io
