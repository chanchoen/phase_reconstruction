#include "core/io/ply/splat_ply_readability_calculator.h"
#include "domain/splat/gaussian_set.h"

#include <limits>
#include <string>

namespace phase::core::io {

bool SplatPlyReadabilityCalculator::Run(const PlyHeader& header, std::uintmax_t file_size) {
  if (header.format() != PlyFormat::kBinaryLittleEndian || file_size < header.data_offset()) {
    return false;
  }
  const std::uint64_t available = file_size - header.data_offset();
  std::uint64_t offset = 0;
  for (const auto& element : header.elements()) {
    if (element.properties().empty()) {
      return false;
    }
    std::uint64_t stride = 0;
    for (const auto& property : element.properties()) {
      if (property.is_list()) {
        return false;
      }
      stride += PlyHeaderReader::ScalarSize(property.type());
    }
    if (element.name() != "vertex") {
      if (element.count() > std::numeric_limits<std::uint64_t>::max() / stride) {
        return false;
      }
      offset += element.count() * stride;
      continue;
    }
    std::size_t rest_count = 0;
    for (const auto& property : element.properties()) {
      rest_count += property.name().starts_with("f_rest_") ? 1 : 0;
    }
    if (rest_count != 0 && !IsShRestCount(rest_count)) {
      return false;
    }
    for (std::size_t rest = 0; rest < rest_count; ++rest) {
      if (!HasScalar(element, ("f_rest_" + std::to_string(rest)).c_str())) {
        return false;
      }
    }
    for (const auto* name : {"x", "y", "z", "f_dc_0", "f_dc_1", "f_dc_2", "opacity", "scale_0",
                             "scale_1", "scale_2", "rot_0", "rot_1", "rot_2", "rot_3"}) {
      if (!HasScalar(element, name)) {
        return false;
      }
    }
    return element.count() > 0 && offset <= available &&
           element.count() <= (available - offset) / stride;
  }
  return false;
}

bool SplatPlyReadabilityCalculator::HasScalar(const PlyElement& element, const char* name) {
  const PlyProperty* property = element.FindProperty(name);
  return property != nullptr && !property->is_list();
}

bool SplatPlyReadabilityCalculator::IsShRestCount(std::size_t rest_count) {
  const std::size_t dc_count =
      static_cast<std::size_t>(domain::splat::GaussianSet::ShColumnCount(0));
  for (int degree = 1; degree <= domain::splat::GaussianSet::kMaxShDegree_; ++degree) {
    if (rest_count ==
        static_cast<std::size_t>(domain::splat::GaussianSet::ShColumnCount(degree)) - dc_count) {
      return true;
    }
  }
  return false;
}

}  // namespace phase::core::io
