#include "domain/frame/optimization_view.h"

#include <utility>

namespace phase::domain::frame {

bool OptimizationView::IsValid() const {
  const Eigen::Index rows = camera_.height();
  const Eigen::Index cols = camera_.width();
  const bool image_fits = image_.IsValid() && ((image_.width() == 0 && image_.height() == 0) ||
                                               (image_.width() == cols && image_.height() == rows));
  const bool weight_fits =
      loss_weight_.size() == 0 || (loss_weight_.rows() == rows && loss_weight_.cols() == cols);
  return camera_.IsValid() && image_fits && weight_fits;
}

const PinholeCamera& OptimizationView::camera() const {
  return camera_;
}

PinholeCamera& OptimizationView::camera() {
  return camera_;
}

void OptimizationView::set_camera(const PinholeCamera& camera) {
  camera_ = camera;
}

const LossWeightPlane& OptimizationView::loss_weight() const {
  return loss_weight_;
}

LossWeightPlane& OptimizationView::loss_weight() {
  return loss_weight_;
}

void OptimizationView::set_loss_weight(const LossWeightPlane& loss_weight) {
  loss_weight_ = loss_weight;
}

const Eigen::MatrixXf& OptimizationView::depth() const {
  static const Eigen::MatrixXf empty;
  return depth_ != nullptr ? *depth_ : empty;
}

const std::shared_ptr<const Eigen::MatrixXf>& OptimizationView::depth_map() const {
  return depth_;
}

void OptimizationView::set_depth(const Eigen::MatrixXf& depth) {
  depth_ = depth.size() == 0 ? nullptr : std::make_shared<const Eigen::MatrixXf>(depth);
}

void OptimizationView::set_depth_map(std::shared_ptr<const Eigen::MatrixXf> depth) {
  depth_ = std::move(depth);
}

const ViewImage& OptimizationView::image() const {
  return image_;
}

ViewImage& OptimizationView::image() {
  return image_;
}

void OptimizationView::set_image(const ViewImage& image) {
  image_ = image;
}

}  // namespace phase::domain::frame
