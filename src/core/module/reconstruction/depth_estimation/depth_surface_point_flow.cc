#include "core/module/reconstruction/depth_estimation/depth_surface_point_flow.h"

#include <algorithm>
#include <numeric>
#include <utility>

#include "wrapped_external/tbb_include.h"

#include "core/geometry/image/pinhole_camera_resolution_converter.h"
#include "core/geometry/sampling/oriented_point_calculator_with_depth_back_projection.h"
#include "core/geometry/sampling/view_point_selector_with_voxel_hash.h"
#include "core/geometry/sampling/view_supported_point_row_calculator_with_voxel_hash.h"
#include "core/geometry/spatial_map/depth_fusion_calculator.h"
#include "core/geometry/spatial_map/depth_scale_field_calculator.h"
#include "core/geometry/statistics/median_calculator.h"
#include "core/geometry/subset_selection/covisible_neighbor_view_calculator.h"
#include "core/geometry/subset_selection/neighbor_view_calculator.h"
#include "core/module/reconstruction/depth_estimation/sparse_point_cloud_merge_calculator.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"

namespace phase::core::module {

float DepthSurfacePointOptions::point_spacing() const {
  return point_spacing_;
}

void DepthSurfacePointOptions::set_point_spacing(float point_spacing) {
  point_spacing_ = point_spacing;
}

DepthSurfacePoints::DepthSurfacePoints()
    : point_cloud_(std::make_shared<const domain::geometry::PointCloud>()),
      point_views_(std::make_shared<const domain::geometry::PointViews>()) {}

DepthSurfacePoints::DepthSurfacePoints(
    std::shared_ptr<const domain::geometry::PointCloud> point_cloud,
    std::shared_ptr<const domain::geometry::PointViews> point_views,
    std::vector<domain::frame::PinholeCamera> cameras, std::size_t fitted_view_count)
    : DepthSurfacePoints() {
  if (IsConsistent(point_cloud, point_views)) {
    point_cloud_ = std::move(point_cloud);
    point_views_ = std::move(point_views);
    cameras_ = std::move(cameras);
    fitted_view_count_ = fitted_view_count;
  }
}

std::size_t DepthSurfacePoints::fitted_view_count() const {
  return fitted_view_count_;
}

const std::shared_ptr<const domain::geometry::PointCloud>& DepthSurfacePoints::point_cloud() const {
  return point_cloud_;
}

const std::shared_ptr<const domain::geometry::PointViews>& DepthSurfacePoints::point_views() const {
  return point_views_;
}

const std::vector<domain::frame::PinholeCamera>& DepthSurfacePoints::cameras() const {
  return cameras_;
}

bool DepthSurfacePoints::IsConsistent(
    const std::shared_ptr<const domain::geometry::PointCloud>& point_cloud,
    const std::shared_ptr<const domain::geometry::PointViews>& point_views) {
  return point_cloud != nullptr && point_views != nullptr &&
         point_views->IsValidFor(point_cloud->size()) &&
         (point_cloud->size() == 0 || point_views->spacing() > 0.0f);
}

std::optional<DepthSurfacePoints> DepthSurfacePointFlow::Run(
    const DepthSurfacePointOptions& options,
    const std::vector<domain::frame::OptimizationView>& views, const Eigen::MatrixXf& sfm_points,
    const std::vector<std::vector<Eigen::Index>>& view_point_rows, ports::DepthEstimator& estimator,
    cache::ViewImageCache& image_cache, std::shared_ptr<ports::ProgressReporter> progress_reporter,
    std::stop_token stop_token) {
  progress_reporter->Report(0.0f);
  if (!IsValidInput(options)) {
    progress_reporter->Report(1.0f);
    return DepthSurfacePoints();
  }
  std::optional<FittedViews> fitted = FitViewDepths(
      views, sfm_points, view_point_rows, estimator, image_cache,
      progress_reporter->GenerateSubReporter(0.0f, kEstimateProgressEnd_), stop_token);
  if (!fitted.has_value()) {
    return std::nullopt;
  }
  const std::size_t fitted_view_count = CountFittedViews(*fitted);
  if (fitted_view_count == 0) {
    progress_reporter->Report(1.0f);
    return DepthSurfacePoints();
  }
  const std::vector<std::vector<std::size_t>> neighbors =
      geometry::CovisibleNeighborViewCalculator::Run(fitted->cameras, sfm_points, view_point_rows,
                                                     kNeighborCount_);
  const Eigen::MatrixXf anchors = CalculateAnchors(
      views, *fitted, neighbors, sfm_points, options.point_spacing(), image_cache, stop_token);
  progress_reporter->Report(kAnchorProgressEnd_);
  const std::vector<Eigen::MatrixXf> refitted = CalculateRefittedDepths(*fitted, anchors);
  progress_reporter->Report(kRefitProgressEnd_);
  DepthSurfacePoints result =
      CalculatePointCloud(views, refitted, fitted->cameras, neighbors, options.point_spacing(),
                          fitted_view_count, image_cache, stop_token);
  if (stop_token.stop_requested()) {
    return std::nullopt;
  }
  progress_reporter->Report(1.0f);
  return result;
}

bool DepthSurfacePointFlow::IsValidInput(const DepthSurfacePointOptions& options) {
  return options.point_spacing() > 0.0f;
}

std::optional<DepthSurfacePointFlow::FittedViews> DepthSurfacePointFlow::FitViewDepths(
    const std::vector<domain::frame::OptimizationView>& views, const Eigen::MatrixXf& sfm_points,
    const std::vector<std::vector<Eigen::Index>>& view_point_rows, ports::DepthEstimator& estimator,
    cache::ViewImageCache& image_cache, std::shared_ptr<ports::ProgressReporter> progress_reporter,
    std::stop_token stop_token) {
  FittedViews fitted;
  fitted.depths.assign(views.size(), Eigen::MatrixXf());
  fitted.cameras.reserve(views.size());
  for (const domain::frame::OptimizationView& view : views) {
    fitted.cameras.push_back(view.camera());
  }
  for (std::size_t call_begin = 0; call_begin < views.size();
       call_begin += ports::DepthEstimator::kViewsPerCall_) {
    if (stop_token.stop_requested()) {
      return std::nullopt;
    }
    const std::size_t call_end =
        std::min(call_begin + ports::DepthEstimator::kViewsPerCall_, views.size());
    std::vector<std::size_t> view_indices;
    std::vector<std::shared_ptr<const domain::frame::RgbImage>> images;
    for (std::size_t view_index = call_begin; view_index < call_end; ++view_index) {
      std::shared_ptr<const domain::frame::RgbImage> image =
          image_cache.ReadCodes(views[view_index].image());
      if (image != nullptr) {
        view_indices.push_back(view_index);
        images.push_back(std::move(image));
      }
    }
    if (!images.empty()) {
      FitEstimates(views, sfm_points, view_point_rows, view_indices, estimator.Estimate(images),
                   &fitted);
    }
    progress_reporter->ReportSteps(call_end, views.size());
  }
  return fitted;
}

void DepthSurfacePointFlow::FitEstimates(
    const std::vector<domain::frame::OptimizationView>& views, const Eigen::MatrixXf& sfm_points,
    const std::vector<std::vector<Eigen::Index>>& view_point_rows,
    const std::vector<std::size_t>& view_indices,
    const std::vector<ports::EstimatedDepth>& estimates, FittedViews* fitted) {
  const std::size_t estimate_count = std::min(estimates.size(), view_indices.size());
  tbb::parallel_for(std::size_t{0}, estimate_count,
                    [&views, &sfm_points, &view_point_rows, &view_indices, &estimates,
                     fitted](std::size_t estimate_index) {
                      const std::size_t view_index = view_indices[estimate_index];
                      FitViewDepth(views[view_index],
                                   CalculateAnchorPoints(sfm_points, view_point_rows, view_index),
                                   view_index, estimates[estimate_index], fitted);
                    });
}

void DepthSurfacePointFlow::FitViewDepth(const domain::frame::OptimizationView& view,
                                         const Eigen::MatrixXf& anchor_points,
                                         std::size_t view_index,
                                         const ports::EstimatedDepth& estimate,
                                         FittedViews* fitted) {
  const std::optional<domain::frame::PinholeCamera> camera =
      geometry::PinholeCameraResolutionConverter::Run(view.camera(),
                                                      static_cast<int>(estimate.depth().cols()),
                                                      static_cast<int>(estimate.depth().rows()));
  if (!camera.has_value()) {
    return;
  }
  std::optional<Eigen::MatrixXf> depth =
      geometry::DepthScaleFieldCalculator::Run(estimate.depth(), *camera, anchor_points);
  if (!depth.has_value()) {
    return;
  }
  fitted->depths[view_index] = std::move(*depth);
  fitted->cameras[view_index] = *camera;
}

Eigen::MatrixXf DepthSurfacePointFlow::CalculateAnchorPoints(
    const Eigen::MatrixXf& sfm_points,
    const std::vector<std::vector<Eigen::Index>>& view_point_rows, std::size_t view_index) {
  if (view_point_rows.size() <= view_index) {
    return sfm_points;
  }
  return StackRows(sfm_points, view_point_rows[view_index]);
}

std::size_t DepthSurfacePointFlow::CountFittedViews(const FittedViews& fitted) {
  std::size_t count = 0;
  for (const Eigen::MatrixXf& depth : fitted.depths) {
    count += depth.size() > 0 ? 1 : 0;
  }
  return count;
}

Eigen::MatrixXf DepthSurfacePointFlow::CalculateAnchors(
    const std::vector<domain::frame::OptimizationView>& views, const FittedViews& fitted,
    const std::vector<std::vector<std::size_t>>& neighbors, const Eigen::MatrixXf& sfm_points,
    float point_spacing, cache::ViewImageCache& image_cache, std::stop_token stop_token) {
  domain::geometry::PointCloud supported;
  supported.positions() = SelectSupportedPoints(
      views, fitted, neighbors, SparsePointCloudMergeCalculator::kVoxelGrowth_ * point_spacing,
      image_cache, stop_token);
  domain::frame::SparseModel sfm;
  sfm.point_positions() = sfm_points;
  domain::frame::SparseModel merged = SparsePointCloudMergeCalculator::Run(
      sfm, supported, point_spacing, SparsePointCloudMergeCalculator::kDefaultPointBudget_);
  return std::move(merged.point_positions());
}

Eigen::MatrixXf DepthSurfacePointFlow::SelectSupportedPoints(
    const std::vector<domain::frame::OptimizationView>& views, const FittedViews& fitted,
    const std::vector<std::vector<std::size_t>>& neighbors, float voxel_size,
    cache::ViewImageCache& image_cache, std::stop_token stop_token) {
  const Candidates candidates = LiftConsistentPixels(
      views, fitted.depths, fitted.cameras, neighbors,
      kViewCellVoxels_ * CalculateStartVoxelSize(fitted), image_cache, stop_token);
  std::vector<Eigen::Index> all_rows(static_cast<std::size_t>(candidates.positions.rows()));
  std::iota(all_rows.begin(), all_rows.end(), Eigen::Index{0});
  return StackRows(candidates.positions, SelectViewSupportedRows(candidates, all_rows, voxel_size));
}

std::vector<Eigen::MatrixXf> DepthSurfacePointFlow::CalculateRefittedDepths(
    const FittedViews& fitted, const Eigen::MatrixXf& anchors) {
  std::vector<Eigen::MatrixXf> refitted(fitted.depths.size());
  tbb::parallel_for(std::size_t{0}, fitted.depths.size(),
                    [&fitted, &anchors, &refitted](std::size_t view_index) {
                      RefitViewDepth(fitted, anchors, view_index, &refitted);
                    });
  return refitted;
}

void DepthSurfacePointFlow::RefitViewDepth(const FittedViews& fitted,
                                           const Eigen::MatrixXf& anchors, std::size_t view_index,
                                           std::vector<Eigen::MatrixXf>* refitted) {
  const Eigen::MatrixXf& depth = fitted.depths[view_index];
  if (depth.size() == 0) {
    return;
  }
  std::optional<Eigen::MatrixXf> aligned =
      geometry::DepthScaleFieldCalculator::Run(depth, fitted.cameras[view_index], anchors);
  (*refitted)[view_index] = aligned.has_value() ? std::move(*aligned) : depth;
}

DepthSurfacePoints DepthSurfacePointFlow::CalculatePointCloud(
    const std::vector<domain::frame::OptimizationView>& views,
    const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras,
    const std::vector<std::vector<std::size_t>>& neighbors, float point_spacing,
    std::size_t fitted_view_count, cache::ViewImageCache& image_cache, std::stop_token stop_token) {
  Candidates candidates = LiftConsistentPixels(views, depths, cameras, neighbors, point_spacing,
                                               image_cache, stop_token);
  FuseCandidates(depths, cameras, &candidates);
  const geometry::ViewPointSelection selection = geometry::ViewPointSelectorWithVoxelHash::Run(
      candidates.positions, candidates.view_indices, point_spacing, kMaxPointCloudVoxelCount_);
  const std::vector<Eigen::Index> rows =
      SelectViewSupportedRows(candidates, selection.rows(), selection.voxel_size());
  const Eigen::Index count = static_cast<Eigen::Index>(rows.size());
  std::shared_ptr<domain::geometry::PointCloud> cloud =
      std::make_shared<domain::geometry::PointCloud>();
  std::shared_ptr<domain::geometry::PointViews> point_views =
      std::make_shared<domain::geometry::PointViews>();
  Eigen::VectorXi view_indices(count);
  cloud->positions().resize(count, 3);
  cloud->colors().resize(count, 3);
  cloud->normals().resize(count, 3);
  for (Eigen::Index kept = 0; kept < count; ++kept) {
    const Eigen::Index row = rows[static_cast<std::size_t>(kept)];
    cloud->positions().row(kept) = candidates.positions.row(row);
    cloud->colors().row(kept) = candidates.colors.row(row);
    cloud->normals().row(kept) = candidates.normals.row(row);
    view_indices(kept) = candidates.view_indices(row);
  }
  point_views->SetSingleViews(view_indices);
  point_views->set_spacing(selection.voxel_size());
  return DepthSurfacePoints(std::move(cloud), std::move(point_views), cameras, fitted_view_count);
}

DepthSurfacePointFlow::Candidates DepthSurfacePointFlow::LiftConsistentPixels(
    const std::vector<domain::frame::OptimizationView>& views,
    const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras,
    const std::vector<std::vector<std::size_t>>& neighbors, float cell_size,
    cache::ViewImageCache& image_cache, std::stop_token stop_token) {
  std::vector<std::shared_ptr<domain::geometry::PointCloud>> clouds(views.size());
  LiftViews(views, depths, cameras, neighbors, cell_size, image_cache, stop_token, &clouds);
  return GatherCandidates(clouds);
}

void DepthSurfacePointFlow::LiftViews(
    const std::vector<domain::frame::OptimizationView>& views,
    const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras,
    const std::vector<std::vector<std::size_t>>& neighbors, float cell_size,
    cache::ViewImageCache& image_cache, std::stop_token stop_token,
    std::vector<std::shared_ptr<domain::geometry::PointCloud>>* clouds) {
  tbb::parallel_for(std::size_t{0}, views.size(),
                    [&views, &depths, &cameras, &neighbors, &image_cache, cell_size, stop_token,
                     clouds](std::size_t view_index) {
                      if (depths[view_index].size() == 0 || stop_token.stop_requested()) {
                        return;
                      }
                      (*clouds)[view_index] =
                          LiftView(views[view_index], depths, cameras, view_index,
                                   neighbors[view_index], cell_size, image_cache);
                    });
}

std::shared_ptr<domain::geometry::PointCloud> DepthSurfacePointFlow::LiftView(
    const domain::frame::OptimizationView& view, const std::vector<Eigen::MatrixXf>& depths,
    const std::vector<domain::frame::PinholeCamera>& cameras, std::size_t view_index,
    const std::vector<std::size_t>& neighbors, float cell_size,
    cache::ViewImageCache& image_cache) {
  const std::optional<geometry::DepthAgreement> agreement =
      geometry::DepthConsistencyCalculator::Run(depths, cameras, view_index, neighbors);
  if (!agreement.has_value()) {
    return nullptr;
  }
  const std::optional<domain::frame::RenderedImage> target = image_cache.Target(view);
  if (!target.has_value() || !target->IsValid()) {
    return nullptr;
  }
  return geometry::OrientedPointCalculatorWithDepthBackProjection::Run(
      cameras[view_index], *target, depths[view_index], MaskDepth(depths[view_index], *agreement),
      cell_size);
}

Eigen::MatrixXf DepthSurfacePointFlow::MaskDepth(const Eigen::MatrixXf& depth,
                                                 const geometry::DepthAgreement& agreement) {
  const Eigen::MatrixXi& agreement_counts = agreement.agreement_counts();
  const Eigen::MatrixXi& conflict_counts = agreement.conflict_counts();
  const Eigen::MatrixXi& occlusion_counts = agreement.occlusion_counts();
  Eigen::MatrixXf masked = Eigen::MatrixXf::Zero(depth.rows(), depth.cols());
  if (agreement_counts.rows() != depth.rows() || agreement_counts.cols() != depth.cols() ||
      conflict_counts.rows() != depth.rows() || conflict_counts.cols() != depth.cols() ||
      occlusion_counts.rows() != depth.rows() || occlusion_counts.cols() != depth.cols()) {
    return masked;
  }
  for (Eigen::Index pixel = 0; pixel < depth.size(); ++pixel) {
    if (depth.data()[pixel] > 0.0f && agreement_counts.data()[pixel] >= kMinAgreementCount_ &&
        conflict_counts.data()[pixel] <= kMaxConflictCount_ &&
        occlusion_counts.data()[pixel] <= kMaxOcclusionCount_) {
      masked.data()[pixel] = depth.data()[pixel];
    }
  }
  return masked;
}

DepthSurfacePointFlow::Candidates DepthSurfacePointFlow::GatherCandidates(
    const std::vector<std::shared_ptr<domain::geometry::PointCloud>>& clouds) {
  Eigen::Index candidate_count = 0;
  for (const std::shared_ptr<domain::geometry::PointCloud>& cloud : clouds) {
    candidate_count += cloud != nullptr ? cloud->positions().rows() : 0;
  }
  Candidates candidates;
  candidates.positions.resize(candidate_count, 3);
  candidates.colors.resize(candidate_count, 3);
  candidates.normals.resize(candidate_count, 3);
  candidates.view_indices.resize(candidate_count);
  Eigen::Index offset = 0;
  for (std::size_t view_index = 0; view_index < clouds.size(); ++view_index) {
    const std::shared_ptr<domain::geometry::PointCloud>& cloud = clouds[view_index];
    if (cloud == nullptr || cloud->positions().rows() == 0) {
      continue;
    }
    const Eigen::Index rows = cloud->positions().rows();
    candidates.positions.middleRows(offset, rows) = cloud->positions();
    candidates.colors.middleRows(offset, rows) = cloud->colors();
    candidates.normals.middleRows(offset, rows) = cloud->normals();
    candidates.view_indices.segment(offset, rows).setConstant(static_cast<int>(view_index));
    offset += rows;
  }
  return candidates;
}

void DepthSurfacePointFlow::FuseCandidates(const std::vector<Eigen::MatrixXf>& depths,
                                           const std::vector<domain::frame::PinholeCamera>& cameras,
                                           Candidates* candidates) {
  std::optional<Eigen::MatrixXf> fused = geometry::DepthFusionCalculator::Run(
      candidates->positions, candidates->normals, candidates->view_indices, depths, cameras,
      geometry::NeighborViewCalculator::Run(cameras, kFusionNeighborCount_));
  if (fused.has_value()) {
    candidates->positions = std::move(*fused);
  }
}

std::vector<Eigen::Index> DepthSurfacePointFlow::SelectViewSupportedRows(
    const Candidates& candidates, const std::vector<Eigen::Index>& rows, float voxel_size) {
  Eigen::VectorXi view_indices(static_cast<Eigen::Index>(rows.size()));
  for (std::size_t kept = 0; kept < rows.size(); ++kept) {
    view_indices(static_cast<Eigen::Index>(kept)) = candidates.view_indices(rows[kept]);
  }
  std::vector<Eigen::Index> supported_rows;
  for (const Eigen::Index kept : geometry::ViewSupportedPointRowCalculatorWithVoxelHash::Run(
           StackRows(candidates.positions, rows), view_indices, voxel_size,
           kMinSupportViewCount_)) {
    supported_rows.push_back(rows[static_cast<std::size_t>(kept)]);
  }
  return supported_rows;
}

Eigen::MatrixXf DepthSurfacePointFlow::StackRows(const Eigen::MatrixXf& positions,
                                                 const std::vector<Eigen::Index>& rows) {
  Eigen::MatrixXf stacked(static_cast<Eigen::Index>(rows.size()), 3);
  for (std::size_t kept = 0; kept < rows.size(); ++kept) {
    stacked.row(static_cast<Eigen::Index>(kept)) = positions.row(rows[kept]);
  }
  return stacked;
}

float DepthSurfacePointFlow::CalculateStartVoxelSize(const FittedViews& fitted) {
  std::vector<float> covered;
  for (std::size_t view_index = 0; view_index < fitted.depths.size(); ++view_index) {
    const Eigen::MatrixXf& depth = fitted.depths[view_index];
    std::vector<float> values;
    values.reserve(static_cast<std::size_t>(depth.size()));
    for (Eigen::Index pixel = 0; pixel < depth.size(); ++pixel) {
      if (depth.data()[pixel] > 0.0f) {
        values.push_back(depth.data()[pixel]);
      }
    }
    if (!values.empty() && fitted.cameras[view_index].fx() > 0.0f) {
      covered.push_back(geometry::MedianCalculator::Run(std::move(values)) /
                        fitted.cameras[view_index].fx());
    }
  }
  return kVoxelPixels_ * geometry::MedianCalculator::Run(std::move(covered));
}

}  // namespace phase::core::module
