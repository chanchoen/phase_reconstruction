#ifndef DOMAIN_SPLAT_GAUSSIAN_LABELS_H_
#define DOMAIN_SPLAT_GAUSSIAN_LABELS_H_

#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::splat {

class GaussianLabels {
 public:
  bool IsValidFor(Eigen::Index gaussian_count) const;
  int InstanceCount() const;

  const Eigen::VectorXi& instance_ids() const;
  Eigen::VectorXi& instance_ids();
  void set_instance_ids(const Eigen::VectorXi& instance_ids);
  const Eigen::VectorXf& confidence() const;
  Eigen::VectorXf& confidence();
  void set_confidence(const Eigen::VectorXf& confidence);
  const std::vector<std::string>& class_names() const;
  std::vector<std::string>& class_names();
  void set_class_names(const std::vector<std::string>& class_names);

 private:
  Eigen::VectorXi instance_ids_;
  Eigen::VectorXf confidence_;
  std::vector<std::string> class_names_;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_GAUSSIAN_LABELS_H_
