#include "domain/splat/gaussian_labels.h"

#include <algorithm>

namespace phase::domain::splat {

bool GaussianLabels::IsValidFor(Eigen::Index gaussian_count) const {
  return instance_ids_.size() == gaussian_count && confidence_.size() == gaussian_count;
}

int GaussianLabels::InstanceCount() const {
  int highest = 0;
  for (Eigen::Index row = 0; row < instance_ids_.size(); ++row) {
    highest = std::max(highest, instance_ids_(row));
  }
  return highest;
}

const Eigen::VectorXi& GaussianLabels::instance_ids() const {
  return instance_ids_;
}

Eigen::VectorXi& GaussianLabels::instance_ids() {
  return instance_ids_;
}

void GaussianLabels::set_instance_ids(const Eigen::VectorXi& instance_ids) {
  instance_ids_ = instance_ids;
}

const Eigen::VectorXf& GaussianLabels::confidence() const {
  return confidence_;
}

Eigen::VectorXf& GaussianLabels::confidence() {
  return confidence_;
}

void GaussianLabels::set_confidence(const Eigen::VectorXf& confidence) {
  confidence_ = confidence;
}

const std::vector<std::string>& GaussianLabels::class_names() const {
  return class_names_;
}

std::vector<std::string>& GaussianLabels::class_names() {
  return class_names_;
}

void GaussianLabels::set_class_names(const std::vector<std::string>& class_names) {
  class_names_ = class_names;
}

}  // namespace phase::domain::splat
