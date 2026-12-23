#ifndef DOMAIN_GEOMETRY_GEOMETRY_OBJECT_INSTANCE_H_
#define DOMAIN_GEOMETRY_GEOMETRY_OBJECT_INSTANCE_H_

#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/geometry_object.h"

namespace phase::domain::geometry {

class GeometryObjectInstance : public GeometryObject {
 public:
  static bool IsAscendingUnique(const std::vector<int>& rows);

  Eigen::Index size() const override;
  const std::shared_ptr<const std::vector<int>>& rows() const;

 protected:
  GeometryObjectInstance() = default;
  explicit GeometryObjectInstance(std::shared_ptr<const std::vector<int>> rows);

 private:
  std::shared_ptr<const std::vector<int>> rows_;
};

}  // namespace phase::domain::geometry

#endif  // DOMAIN_GEOMETRY_GEOMETRY_OBJECT_INSTANCE_H_
