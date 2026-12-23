#include "domain/frame/capture_set.h"

#include <cmath>
#include <initializer_list>
#include <utility>

namespace phase::domain::frame {

Eigen::Index CaptureSet::size() const {
  return static_cast<Eigen::Index>(views_.size());
}

bool CaptureSet::IsValid() const {
  for (const std::size_t count : {image_names_.size(), mask_sources_.size(), timestamps_.size(),
                                  source_frame_indices_.size(), model_images_.size()}) {
    if (count != 0 && count != views_.size()) {
      return false;
    }
  }
  return width_ >= 0 && height_ >= 0 && frame_count_ >= 0 && std::isfinite(frame_rate_) &&
         frame_rate_ >= 0.0 && std::isfinite(start_time_);
}

std::vector<std::shared_ptr<const ViewImageSource>> CaptureSet::ImageSources() const {
  std::vector<std::shared_ptr<const ViewImageSource>> sources;
  sources.reserve(views_.size());
  for (const OptimizationView& view : views_) {
    sources.push_back(view.image().source());
  }
  return sources;
}

void CaptureSet::SetImageSources(
    const std::vector<std::shared_ptr<const ViewImageSource>>& sources) {
  if (views_.size() < sources.size()) {
    views_.resize(sources.size());
  }
  for (std::size_t index = 0; index < sources.size(); ++index) {
    ViewImage& image = views_[index].image();
    image.set_source(sources[index]);
    if (sources[index] != nullptr) {
      image.set_width(sources[index]->width());
      image.set_height(sources[index]->height());
    }
  }
}

std::vector<std::shared_ptr<const RgbImage>> CaptureSet::Images() const {
  std::vector<std::shared_ptr<const RgbImage>> images;
  images.reserve(views_.size());
  for (const OptimizationView& view : views_) {
    images.push_back(view.image().codes());
  }
  return images;
}

void CaptureSet::SetImages(const std::vector<std::shared_ptr<const RgbImage>>& images) {
  if (views_.size() < images.size()) {
    views_.resize(images.size());
  }
  for (std::size_t index = 0; index < images.size(); ++index) {
    ViewImage& image = views_[index].image();
    image.set_codes(images[index]);
    if (images[index] != nullptr) {
      image.set_width(images[index]->width());
      image.set_height(images[index]->height());
    }
  }
}

std::vector<PinholeCamera> CaptureSet::Cameras() const {
  std::vector<PinholeCamera> cameras;
  cameras.reserve(views_.size());
  for (const OptimizationView& view : views_) {
    cameras.push_back(view.camera());
  }
  return cameras;
}

void CaptureSet::SetCameras(const std::vector<PinholeCamera>& cameras) {
  if (views_.size() < cameras.size()) {
    views_.resize(cameras.size());
  }
  for (std::size_t index = 0; index < cameras.size(); ++index) {
    views_[index].set_camera(cameras[index]);
  }
}

std::vector<std::shared_ptr<const Eigen::MatrixXf>> CaptureSet::Depths() const {
  std::vector<std::shared_ptr<const Eigen::MatrixXf>> depths;
  depths.reserve(views_.size());
  for (const OptimizationView& view : views_) {
    depths.push_back(view.depth_map());
  }
  return depths;
}

void CaptureSet::SetDepths(const std::vector<std::shared_ptr<const Eigen::MatrixXf>>& depths) {
  if (views_.size() < depths.size()) {
    views_.resize(depths.size());
  }
  for (std::size_t index = 0; index < depths.size(); ++index) {
    views_[index].set_depth_map(depths[index]);
  }
}

const std::vector<OptimizationView>& CaptureSet::views() const {
  return views_;
}

std::vector<OptimizationView>& CaptureSet::views() {
  return views_;
}

void CaptureSet::set_views(const std::vector<OptimizationView>& views) {
  views_ = views;
}

const std::vector<std::string>& CaptureSet::image_names() const {
  return image_names_;
}

std::vector<std::string>& CaptureSet::image_names() {
  return image_names_;
}

void CaptureSet::set_image_names(const std::vector<std::string>& image_names) {
  image_names_ = image_names;
}

const std::vector<std::shared_ptr<const ViewImageSource>>& CaptureSet::mask_sources() const {
  return mask_sources_;
}

std::vector<std::shared_ptr<const ViewImageSource>>& CaptureSet::mask_sources() {
  return mask_sources_;
}

void CaptureSet::set_mask_sources(
    const std::vector<std::shared_ptr<const ViewImageSource>>& mask_sources) {
  mask_sources_ = mask_sources;
}

const std::vector<double>& CaptureSet::timestamps() const {
  return timestamps_;
}

std::vector<double>& CaptureSet::timestamps() {
  return timestamps_;
}

void CaptureSet::set_timestamps(const std::vector<double>& timestamps) {
  timestamps_ = timestamps;
}

const std::vector<std::int64_t>& CaptureSet::source_frame_indices() const {
  return source_frame_indices_;
}

std::vector<std::int64_t>& CaptureSet::source_frame_indices() {
  return source_frame_indices_;
}

void CaptureSet::set_source_frame_indices(const std::vector<std::int64_t>& source_frame_indices) {
  source_frame_indices_ = source_frame_indices;
}

const std::shared_ptr<const CameraTrajectory>& CaptureSet::trajectory() const {
  return trajectory_;
}

void CaptureSet::set_trajectory(std::shared_ptr<const CameraTrajectory> trajectory) {
  trajectory_ = std::move(trajectory);
}

const std::shared_ptr<const std::vector<std::uint8_t>>& CaptureSet::depth_stream() const {
  return depth_stream_;
}

void CaptureSet::set_depth_stream(std::shared_ptr<const std::vector<std::uint8_t>> depth_stream) {
  depth_stream_ = std::move(depth_stream);
}

int CaptureSet::width() const {
  return width_;
}

void CaptureSet::set_width(int width) {
  width_ = width;
}

int CaptureSet::height() const {
  return height_;
}

void CaptureSet::set_height(int height) {
  height_ = height;
}

double CaptureSet::frame_rate() const {
  return frame_rate_;
}

void CaptureSet::set_frame_rate(double frame_rate) {
  frame_rate_ = frame_rate;
}

std::int64_t CaptureSet::frame_count() const {
  return frame_count_;
}

void CaptureSet::set_frame_count(std::int64_t frame_count) {
  frame_count_ = frame_count;
}

double CaptureSet::start_time() const {
  return start_time_;
}

void CaptureSet::set_start_time(double start_time) {
  start_time_ = start_time;
}

bool CaptureSet::is_stopped() const {
  return is_stopped_;
}

void CaptureSet::set_is_stopped(bool is_stopped) {
  is_stopped_ = is_stopped;
}

const std::vector<SparseImage>& CaptureSet::model_images() const {
  return model_images_;
}

std::vector<SparseImage>& CaptureSet::model_images() {
  return model_images_;
}

void CaptureSet::set_model_images(const std::vector<SparseImage>& model_images) {
  model_images_ = model_images;
}

const std::map<std::uint32_t, SparseCamera>& CaptureSet::lens_models() const {
  return lens_models_;
}

std::map<std::uint32_t, SparseCamera>& CaptureSet::lens_models() {
  return lens_models_;
}

void CaptureSet::set_lens_models(const std::map<std::uint32_t, SparseCamera>& lens_models) {
  lens_models_ = lens_models;
}

const std::vector<std::uint32_t>& CaptureSet::skipped_camera_ids() const {
  return skipped_camera_ids_;
}

std::vector<std::uint32_t>& CaptureSet::skipped_camera_ids() {
  return skipped_camera_ids_;
}

void CaptureSet::set_skipped_camera_ids(const std::vector<std::uint32_t>& skipped_camera_ids) {
  skipped_camera_ids_ = skipped_camera_ids;
}

const std::vector<std::uint32_t>& CaptureSet::skipped_image_ids() const {
  return skipped_image_ids_;
}

std::vector<std::uint32_t>& CaptureSet::skipped_image_ids() {
  return skipped_image_ids_;
}

void CaptureSet::set_skipped_image_ids(const std::vector<std::uint32_t>& skipped_image_ids) {
  skipped_image_ids_ = skipped_image_ids;
}

const std::map<std::uint32_t, std::string>& CaptureSet::skipped_camera_models() const {
  return skipped_camera_models_;
}

std::map<std::uint32_t, std::string>& CaptureSet::skipped_camera_models() {
  return skipped_camera_models_;
}

void CaptureSet::set_skipped_camera_models(
    const std::map<std::uint32_t, std::string>& skipped_camera_models) {
  skipped_camera_models_ = skipped_camera_models;
}

const std::vector<SparseImage>& CaptureSet::skipped_images() const {
  return skipped_images_;
}

std::vector<SparseImage>& CaptureSet::skipped_images() {
  return skipped_images_;
}

void CaptureSet::set_skipped_images(const std::vector<SparseImage>& skipped_images) {
  skipped_images_ = skipped_images;
}

}  // namespace phase::domain::frame
