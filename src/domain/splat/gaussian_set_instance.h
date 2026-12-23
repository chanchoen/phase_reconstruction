#ifndef DOMAIN_SPLAT_GAUSSIAN_SET_INSTANCE_H_
#define DOMAIN_SPLAT_GAUSSIAN_SET_INSTANCE_H_

#include <memory>
#include <vector>

#include "domain/geometry/geometry_object_instance.h"
#include "domain/splat/gaussian_set.h"

namespace phase::domain::splat {

class GaussianSetInstance : public geometry::GeometryObjectInstance {
 public:
  GaussianSetInstance() = default;
  GaussianSetInstance(std::shared_ptr<const GaussianSet> source,
                      std::shared_ptr<const std::vector<int>> rows);

  const std::shared_ptr<const GaussianSet>& source() const;

  bool IsValid() const override;

 private:
  std::shared_ptr<const GaussianSet> source_;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_GAUSSIAN_SET_INSTANCE_H_
