#ifndef DOMAIN_GEOMETRY_POINT_VIEWS_H_
#define DOMAIN_GEOMETRY_POINT_VIEWS_H_

#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/geometry_object.h"

namespace phase::domain::geometry {

class PointViews : public GeometryObject {
 public:
  Eigen::Index size() const override;
  bool IsValid() const override;
  bool IsValidFor(Eigen::Index point_count) const;
  bool HasTracks() const;
  Eigen::VectorXi FirstViews() const;
  void SetSingleViews(const Eigen::VectorXi& views);

  const std::vector<std::uint64_t>& point_ids() const;
  std::vector<std::uint64_t>& point_ids();
  void set_point_ids(const std::vector<std::uint64_t>& point_ids);
  const Eigen::VectorXf& errors() const;
  Eigen::VectorXf& errors();
  void set_errors(const Eigen::VectorXf& errors);
  const Eigen::VectorXi& track_lengths() const;
  Eigen::VectorXi& track_lengths();
  void set_track_lengths(const Eigen::VectorXi& track_lengths);
  const Eigen::VectorXi& track_views() const;
  Eigen::VectorXi& track_views();
  void set_track_views(const Eigen::VectorXi& track_views);
  float spacing() const;
  void set_spacing(float spacing);

  static constexpr int kUnknownView_ = -1;

 private:
  std::vector<std::uint64_t> point_ids_;
  Eigen::VectorXf errors_;
  Eigen::VectorXi track_lengths_;
  Eigen::VectorXi track_views_;
  float spacing_ = 0.0f;
};

}  // namespace phase::domain::geometry

#endif  // DOMAIN_GEOMETRY_POINT_VIEWS_H_
