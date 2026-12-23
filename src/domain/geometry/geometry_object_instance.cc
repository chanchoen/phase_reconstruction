#include "domain/geometry/geometry_object_instance.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace phase::domain::geometry {

bool GeometryObjectInstance::IsAscendingUnique(const std::vector<int>& rows) {
  int previous = -1;
  for (const int row : rows) {
    if (row <= previous) {
      return false;
    }
    previous = row;
  }
  return true;
}

Eigen::Index GeometryObjectInstance::size() const {
  return rows_ != nullptr ? static_cast<Eigen::Index>(rows_->size()) : 0;
}

const std::shared_ptr<const std::vector<int>>& GeometryObjectInstance::rows() const {
  return rows_;
}

GeometryObjectInstance::GeometryObjectInstance(std::shared_ptr<const std::vector<int>> rows)
    : rows_(std::move(rows)) {
  if (rows_ != nullptr && !IsAscendingUnique(*rows_)) {
    throw std::invalid_argument(
        "GeometryObjectInstance: rows must be ascending, unique and not negative");
  }
}

}  // namespace phase::domain::geometry
