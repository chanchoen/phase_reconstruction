#ifndef APPS_LIBRARY_RECONSTRUCTED_POINT_CLOUD_CONVERTER_H_
#define APPS_LIBRARY_RECONSTRUCTED_POINT_CLOUD_CONVERTER_H_

#include <memory>

#include "domain/geometry/point_cloud.h"
#include "phase/reconstructed_point_cloud.h"

namespace phase::apps::library {

class ReconstructedPointCloudConverter {
 public:
  static std::shared_ptr<const ReconstructedPointCloud> Run(
      const domain::geometry::PointCloud& point_cloud);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_RECONSTRUCTED_POINT_CLOUD_CONVERTER_H_
