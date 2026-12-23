#ifndef CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_DEPTH_SURFACE_POINT_FLOW_H_
#define CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_DEPTH_SURFACE_POINT_FLOW_H_

#include <cstddef>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/cache/view_image_cache.h"
#include "core/geometry/spatial_map/depth_consistency_calculator.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/depth_estimator.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/geometry/point_cloud.h"
#include "domain/geometry/point_views.h"

namespace phase::core::module {

class DepthSurfacePointOptions {
 public:
  float point_spacing() const;
  void set_point_spacing(float point_spacing);

  static constexpr float kDefaultPointSpacing_ = 0.02f;

 private:
  float point_spacing_ = kDefaultPointSpacing_;
};

class DepthSurfacePoints {
 public:
  DepthSurfacePoints();
  DepthSurfacePoints(std::shared_ptr<const domain::geometry::PointCloud> point_cloud,
                     std::shared_ptr<const domain::geometry::PointViews> point_views,
                     std::vector<domain::frame::PinholeCamera> cameras,
                     std::size_t fitted_view_count);

  std::size_t fitted_view_count() const;
  const std::shared_ptr<const domain::geometry::PointCloud>& point_cloud() const;
  const std::shared_ptr<const domain::geometry::PointViews>& point_views() const;
  const std::vector<domain::frame::PinholeCamera>& cameras() const;

 private:
  static bool IsConsistent(const std::shared_ptr<const domain::geometry::PointCloud>& point_cloud,
                           const std::shared_ptr<const domain::geometry::PointViews>& point_views);

  std::shared_ptr<const domain::geometry::PointCloud> point_cloud_;
  std::shared_ptr<const domain::geometry::PointViews> point_views_;
  std::vector<domain::frame::PinholeCamera> cameras_;
  std::size_t fitted_view_count_ = 0;
};

class DepthSurfacePointFlow {
 public:
  static std::optional<DepthSurfacePoints> Run(
      const DepthSurfacePointOptions& options,
      const std::vector<domain::frame::OptimizationView>& views, const Eigen::MatrixXf& sfm_points,
      const std::vector<std::vector<Eigen::Index>>& view_point_rows,
      ports::DepthEstimator& estimator, cache::ViewImageCache& image_cache,
      std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token);

 private:
  static constexpr std::size_t kNeighborCount_ = 4;
  static constexpr std::size_t kFusionNeighborCount_ = 24;
  static constexpr int kMinAgreementCount_ = 2;
  static constexpr int kMaxConflictCount_ = 0;
  static constexpr int kMaxOcclusionCount_ = 0;
  static constexpr std::size_t kMinSupportViewCount_ = 2;
  static constexpr float kVoxelPixels_ = 1.5f;
  static constexpr float kViewCellVoxels_ = 4.0f;
  static constexpr std::size_t kMaxPointCloudVoxelCount_ = 1500000;
  static constexpr float kEstimateProgressEnd_ = 0.6f;
  static constexpr float kAnchorProgressEnd_ = 0.8f;
  static constexpr float kRefitProgressEnd_ = 0.9f;

  struct FittedViews {
    std::vector<Eigen::MatrixXf> depths;
    std::vector<domain::frame::PinholeCamera> cameras;
  };
  struct Candidates {
    Eigen::MatrixXf positions;
    domain::geometry::PointCloud::ColorMatrix colors;
    Eigen::MatrixXf normals;
    Eigen::VectorXi view_indices;
  };

  static bool IsValidInput(const DepthSurfacePointOptions& options);
  static std::optional<FittedViews> FitViewDepths(
      const std::vector<domain::frame::OptimizationView>& views, const Eigen::MatrixXf& sfm_points,
      const std::vector<std::vector<Eigen::Index>>& view_point_rows,
      ports::DepthEstimator& estimator, cache::ViewImageCache& image_cache,
      std::shared_ptr<ports::ProgressReporter> progress_reporter, std::stop_token stop_token);
  static void FitEstimates(const std::vector<domain::frame::OptimizationView>& views,
                           const Eigen::MatrixXf& sfm_points,
                           const std::vector<std::vector<Eigen::Index>>& view_point_rows,
                           const std::vector<std::size_t>& view_indices,
                           const std::vector<ports::EstimatedDepth>& estimates,
                           FittedViews* fitted);
  static void FitViewDepth(const domain::frame::OptimizationView& view,
                           const Eigen::MatrixXf& anchor_points, std::size_t view_index,
                           const ports::EstimatedDepth& estimate, FittedViews* fitted);
  static Eigen::MatrixXf CalculateAnchorPoints(
      const Eigen::MatrixXf& sfm_points,
      const std::vector<std::vector<Eigen::Index>>& view_point_rows, std::size_t view_index);
  static std::size_t CountFittedViews(const FittedViews& fitted);
  static Eigen::MatrixXf CalculateAnchors(const std::vector<domain::frame::OptimizationView>& views,
                                          const FittedViews& fitted,
                                          const std::vector<std::vector<std::size_t>>& neighbors,
                                          const Eigen::MatrixXf& sfm_points, float point_spacing,
                                          cache::ViewImageCache& image_cache,
                                          std::stop_token stop_token);
  static Eigen::MatrixXf SelectSupportedPoints(
      const std::vector<domain::frame::OptimizationView>& views, const FittedViews& fitted,
      const std::vector<std::vector<std::size_t>>& neighbors, float voxel_size,
      cache::ViewImageCache& image_cache, std::stop_token stop_token);
  static std::vector<Eigen::MatrixXf> CalculateRefittedDepths(const FittedViews& fitted,
                                                              const Eigen::MatrixXf& anchors);
  static void RefitViewDepth(const FittedViews& fitted, const Eigen::MatrixXf& anchors,
                             std::size_t view_index, std::vector<Eigen::MatrixXf>* refitted);
  static DepthSurfacePoints CalculatePointCloud(
      const std::vector<domain::frame::OptimizationView>& views,
      const std::vector<Eigen::MatrixXf>& depths,
      const std::vector<domain::frame::PinholeCamera>& cameras,
      const std::vector<std::vector<std::size_t>>& neighbors, float point_spacing,
      std::size_t fitted_view_count, cache::ViewImageCache& image_cache,
      std::stop_token stop_token);
  static Candidates LiftConsistentPixels(const std::vector<domain::frame::OptimizationView>& views,
                                         const std::vector<Eigen::MatrixXf>& depths,
                                         const std::vector<domain::frame::PinholeCamera>& cameras,
                                         const std::vector<std::vector<std::size_t>>& neighbors,
                                         float cell_size, cache::ViewImageCache& image_cache,
                                         std::stop_token stop_token);
  static void LiftViews(const std::vector<domain::frame::OptimizationView>& views,
                        const std::vector<Eigen::MatrixXf>& depths,
                        const std::vector<domain::frame::PinholeCamera>& cameras,
                        const std::vector<std::vector<std::size_t>>& neighbors, float cell_size,
                        cache::ViewImageCache& image_cache, std::stop_token stop_token,
                        std::vector<std::shared_ptr<domain::geometry::PointCloud>>* clouds);
  static std::shared_ptr<domain::geometry::PointCloud> LiftView(
      const domain::frame::OptimizationView& view, const std::vector<Eigen::MatrixXf>& depths,
      const std::vector<domain::frame::PinholeCamera>& cameras, std::size_t view_index,
      const std::vector<std::size_t>& neighbors, float cell_size,
      cache::ViewImageCache& image_cache);
  static Eigen::MatrixXf MaskDepth(const Eigen::MatrixXf& depth,
                                   const geometry::DepthAgreement& agreement);
  static Candidates GatherCandidates(
      const std::vector<std::shared_ptr<domain::geometry::PointCloud>>& clouds);
  static void FuseCandidates(const std::vector<Eigen::MatrixXf>& depths,
                             const std::vector<domain::frame::PinholeCamera>& cameras,
                             Candidates* candidates);
  static std::vector<Eigen::Index> SelectViewSupportedRows(const Candidates& candidates,
                                                           const std::vector<Eigen::Index>& rows,
                                                           float voxel_size);
  static Eigen::MatrixXf StackRows(const Eigen::MatrixXf& positions,
                                   const std::vector<Eigen::Index>& rows);
  static float CalculateStartVoxelSize(const FittedViews& fitted);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_DEPTH_ESTIMATION_DEPTH_SURFACE_POINT_FLOW_H_
