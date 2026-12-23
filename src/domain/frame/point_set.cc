#include "domain/frame/point_set.h"

#include <stdexcept>
#include <utility>

namespace phase::domain::frame {

PointSet::PointSet()
    : point_cloud_(std::make_shared<const geometry::PointCloud>()),
      point_views_(std::make_shared<const geometry::PointViews>()),
      capture_set_(std::make_shared<const CaptureSet>()) {}

PointSet::PointSet(std::shared_ptr<const geometry::PointCloud> point_cloud,
                   std::shared_ptr<const geometry::PointViews> point_views,
                   std::shared_ptr<const CaptureSet> capture_set)
    : point_cloud_(std::move(point_cloud)),
      point_views_(std::move(point_views)),
      capture_set_(std::move(capture_set)) {
  if (point_cloud_ == nullptr || point_views_ == nullptr || capture_set_ == nullptr) {
    throw std::invalid_argument("PointSet: the points, their views or the capture set are missing");
  }
  if (!Agrees(*point_cloud_, *point_views_, *capture_set_)) {
    throw std::invalid_argument(
        "PointSet: the point views do not fit the points or name a view the capture set lacks");
  }
}

Eigen::Index PointSet::size() const {
  return point_cloud_->size();
}

bool PointSet::IsValid() const {
  return Agrees(*point_cloud_, *point_views_, *capture_set_);
}

const std::shared_ptr<const geometry::PointCloud>& PointSet::point_cloud() const {
  return point_cloud_;
}

const std::shared_ptr<const geometry::PointViews>& PointSet::point_views() const {
  return point_views_;
}

const std::shared_ptr<const CaptureSet>& PointSet::capture_set() const {
  return capture_set_;
}

bool PointSet::Agrees(const geometry::PointCloud& point_cloud,
                      const geometry::PointViews& point_views, const CaptureSet& capture_set) {
  if (!point_cloud.IsValid() || !point_views.IsValidFor(point_cloud.size()) ||
      !capture_set.IsValid()) {
    return false;
  }
  const Eigen::VectorXi& track_views = point_views.track_views();
  return track_views.size() == 0 ||
         track_views.maxCoeff() <
             capture_set.size() + static_cast<Eigen::Index>(capture_set.skipped_images().size());
}

}  // namespace phase::domain::frame
