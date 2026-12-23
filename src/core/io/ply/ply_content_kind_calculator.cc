#include "core/io/ply/ply_content_kind_calculator.h"

namespace phase::core::io {

PlyContentKind PlyContentKindCalculator::Run(const PlyHeader& header) {
  const PlyElement* vertex = header.FindElement("vertex");
  if (vertex == nullptr || !HasScalar(*vertex, "x") || !HasScalar(*vertex, "y") ||
      !HasScalar(*vertex, "z")) {
    return PlyContentKind::kUnsupported;
  }
  if (HasScalar(*vertex, "f_dc_0") && HasScalar(*vertex, "opacity") &&
      HasScalar(*vertex, "scale_0") && HasScalar(*vertex, "rot_0")) {
    return PlyContentKind::kSplats;
  }
  return PlyContentKind::kPoints;
}

bool PlyContentKindCalculator::HasScalar(const PlyElement& element, const char* name) {
  const PlyProperty* property = element.FindProperty(name);
  return property != nullptr && !property->is_list();
}

}  // namespace phase::core::io
