#ifndef DOMAIN_FRAME_CAPTURE_SET_H_
#define DOMAIN_FRAME_CAPTURE_SET_H_

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/camera_trajectory.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/sparse_model.h"
#include "domain/frame/view_image_source.h"
#include "domain/geometry/geometry_object.h"

namespace phase::domain::frame {

class CaptureSet : public geometry::GeometryObject {
 public:
  Eigen::Index size() const override;
  bool IsValid() const override;

  std::vector<std::shared_ptr<const ViewImageSource>> ImageSources() const;
  void SetImageSources(const std::vector<std::shared_ptr<const ViewImageSource>>& sources);
  std::vector<std::shared_ptr<const RgbImage>> Images() const;
  void SetImages(const std::vector<std::shared_ptr<const RgbImage>>& images);
  std::vector<PinholeCamera> Cameras() const;
  void SetCameras(const std::vector<PinholeCamera>& cameras);
  std::vector<std::shared_ptr<const Eigen::MatrixXf>> Depths() const;
  void SetDepths(const std::vector<std::shared_ptr<const Eigen::MatrixXf>>& depths);

  const std::vector<OptimizationView>& views() const;
  std::vector<OptimizationView>& views();
  void set_views(const std::vector<OptimizationView>& views);
  const std::vector<std::string>& image_names() const;
  std::vector<std::string>& image_names();
  void set_image_names(const std::vector<std::string>& image_names);
  const std::vector<std::shared_ptr<const ViewImageSource>>& mask_sources() const;
  std::vector<std::shared_ptr<const ViewImageSource>>& mask_sources();
  void set_mask_sources(const std::vector<std::shared_ptr<const ViewImageSource>>& mask_sources);
  const std::vector<double>& timestamps() const;
  std::vector<double>& timestamps();
  void set_timestamps(const std::vector<double>& timestamps);
  const std::vector<std::int64_t>& source_frame_indices() const;
  std::vector<std::int64_t>& source_frame_indices();
  void set_source_frame_indices(const std::vector<std::int64_t>& source_frame_indices);
  const std::shared_ptr<const CameraTrajectory>& trajectory() const;
  void set_trajectory(std::shared_ptr<const CameraTrajectory> trajectory);
  const std::shared_ptr<const std::vector<std::uint8_t>>& depth_stream() const;
  void set_depth_stream(std::shared_ptr<const std::vector<std::uint8_t>> depth_stream);
  int width() const;
  void set_width(int width);
  int height() const;
  void set_height(int height);
  double frame_rate() const;
  void set_frame_rate(double frame_rate);
  std::int64_t frame_count() const;
  void set_frame_count(std::int64_t frame_count);
  double start_time() const;
  void set_start_time(double start_time);
  bool is_stopped() const;
  void set_is_stopped(bool is_stopped);
  const std::vector<SparseImage>& model_images() const;
  std::vector<SparseImage>& model_images();
  void set_model_images(const std::vector<SparseImage>& model_images);
  const std::map<std::uint32_t, SparseCamera>& lens_models() const;
  std::map<std::uint32_t, SparseCamera>& lens_models();
  void set_lens_models(const std::map<std::uint32_t, SparseCamera>& lens_models);
  const std::vector<std::uint32_t>& skipped_camera_ids() const;
  std::vector<std::uint32_t>& skipped_camera_ids();
  void set_skipped_camera_ids(const std::vector<std::uint32_t>& skipped_camera_ids);
  const std::vector<std::uint32_t>& skipped_image_ids() const;
  std::vector<std::uint32_t>& skipped_image_ids();
  void set_skipped_image_ids(const std::vector<std::uint32_t>& skipped_image_ids);
  const std::map<std::uint32_t, std::string>& skipped_camera_models() const;
  std::map<std::uint32_t, std::string>& skipped_camera_models();
  void set_skipped_camera_models(const std::map<std::uint32_t, std::string>& skipped_camera_models);
  const std::vector<SparseImage>& skipped_images() const;
  std::vector<SparseImage>& skipped_images();
  void set_skipped_images(const std::vector<SparseImage>& skipped_images);

 private:
  std::vector<OptimizationView> views_;
  std::vector<std::string> image_names_;
  std::vector<std::shared_ptr<const ViewImageSource>> mask_sources_;
  std::vector<double> timestamps_;
  std::vector<std::int64_t> source_frame_indices_;
  std::shared_ptr<const CameraTrajectory> trajectory_;
  std::shared_ptr<const std::vector<std::uint8_t>> depth_stream_;
  int width_ = 0;
  int height_ = 0;
  double frame_rate_ = 0.0;
  std::int64_t frame_count_ = 0;
  double start_time_ = 0.0;
  bool is_stopped_ = false;
  std::vector<SparseImage> model_images_;
  std::map<std::uint32_t, SparseCamera> lens_models_;
  std::vector<std::uint32_t> skipped_camera_ids_;
  std::vector<std::uint32_t> skipped_image_ids_;
  std::map<std::uint32_t, std::string> skipped_camera_models_;
  std::vector<SparseImage> skipped_images_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_CAPTURE_SET_H_
