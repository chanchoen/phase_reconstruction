#ifndef DOMAIN_FRAME_OPTIMIZATION_VIEW_H_
#define DOMAIN_FRAME_OPTIMIZATION_VIEW_H_

#include <memory>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/view_image.h"

namespace phase::domain::frame {

class OptimizationView {
 public:
  bool IsValid() const;

  const PinholeCamera& camera() const;
  PinholeCamera& camera();
  void set_camera(const PinholeCamera& camera);
  const LossWeightPlane& loss_weight() const;
  LossWeightPlane& loss_weight();
  void set_loss_weight(const LossWeightPlane& loss_weight);
  const Eigen::MatrixXf& depth() const;
  const std::shared_ptr<const Eigen::MatrixXf>& depth_map() const;
  void set_depth(const Eigen::MatrixXf& depth);
  void set_depth_map(std::shared_ptr<const Eigen::MatrixXf> depth);
  const ViewImage& image() const;
  ViewImage& image();
  void set_image(const ViewImage& image);

 private:
  PinholeCamera camera_;
  LossWeightPlane loss_weight_;
  std::shared_ptr<const Eigen::MatrixXf> depth_;
  ViewImage image_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_OPTIMIZATION_VIEW_H_
