#include "domain/splat/gaussian_set_instance.h"

#include <stdexcept>
#include <utility>

namespace phase::domain::splat {

GaussianSetInstance::GaussianSetInstance(std::shared_ptr<const GaussianSet> source,
                                         std::shared_ptr<const std::vector<int>> rows)
    : GeometryObjectInstance(std::move(rows)), source_(std::move(source)) {
  if (source_ == nullptr) {
    throw std::invalid_argument("GaussianSetInstance: the source Gaussians are missing");
  }
  if (this->rows() != nullptr && !this->rows()->empty() &&
      this->rows()->back() >= source_->size()) {
    throw std::invalid_argument("GaussianSetInstance: a row is past the source Gaussians");
  }
}

const std::shared_ptr<const GaussianSet>& GaussianSetInstance::source() const {
  return source_;
}

bool GaussianSetInstance::IsValid() const {
  return source_ != nullptr && rows() != nullptr;
}

}  // namespace phase::domain::splat
