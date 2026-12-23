#ifndef DOMAIN_FRAME_POINT_SET_H_
#define DOMAIN_FRAME_POINT_SET_H_

#include <memory>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/capture_set.h"
#include "domain/geometry/geometry_object.h"
#include "domain/geometry/point_cloud.h"
#include "domain/geometry/point_views.h"

namespace phase::domain::frame {

class PointSet : public geometry::GeometryObject {
 public:
  PointSet();
  PointSet(std::shared_ptr<const geometry::PointCloud> point_cloud,
           std::shared_ptr<const geometry::PointViews> point_views,
           std::shared_ptr<const CaptureSet> capture_set);

  Eigen::Index size() const override;
  bool IsValid() const override;

  const std::shared_ptr<const geometry::PointCloud>& point_cloud() const;
  const std::shared_ptr<const geometry::PointViews>& point_views() const;
  const std::shared_ptr<const CaptureSet>& capture_set() const;

  static bool Agrees(const geometry::PointCloud& point_cloud,
                     const geometry::PointViews& point_views, const CaptureSet& capture_set);

 private:
  std::shared_ptr<const geometry::PointCloud> point_cloud_;
  std::shared_ptr<const geometry::PointViews> point_views_;
  std::shared_ptr<const CaptureSet> capture_set_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_POINT_SET_H_
