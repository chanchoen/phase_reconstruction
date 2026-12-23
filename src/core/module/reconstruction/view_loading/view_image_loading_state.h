#ifndef CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_LOADING_STATE_H_
#define CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_LOADING_STATE_H_

#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "core/geometry/image/undistortion_map_generator.h"
#include "core/module/reconstruction/view_loading/view_loading_result.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::module {

class CameraUndistortion {
 public:
  const geometry::UndistortedPinholeIntrinsics& intrinsics() const;
  geometry::UndistortedPinholeIntrinsics& intrinsics();
  void set_intrinsics(const geometry::UndistortedPinholeIntrinsics& intrinsics);
  const std::shared_ptr<const geometry::UndistortionMap>& map() const;
  void set_map(std::shared_ptr<const geometry::UndistortionMap> map);
  const std::string& key() const;
  void set_key(const std::string& key);

 private:
  geometry::UndistortedPinholeIntrinsics intrinsics_;
  std::shared_ptr<const geometry::UndistortionMap> map_;
  std::string key_;
};

class ViewImagePlan {
 public:
  const domain::frame::SparseImage* image() const;
  void set_image(const domain::frame::SparseImage* image);
  const std::optional<ViewImageSkipReason>& skip_reason() const;
  void set_skip_reason(const std::optional<ViewImageSkipReason>& skip_reason);
  const domain::frame::PinholeCamera& camera() const;
  domain::frame::PinholeCamera& camera();
  void set_camera(const domain::frame::PinholeCamera& camera);
  const domain::frame::SparseCamera* sparse_camera() const;
  void set_sparse_camera(const domain::frame::SparseCamera* sparse_camera);
  const CameraUndistortion* undistortion() const;
  void set_undistortion(const CameraUndistortion* undistortion);
  const std::shared_ptr<const domain::frame::ViewImageSource>& stored_source() const;
  void set_stored_source(std::shared_ptr<const domain::frame::ViewImageSource> stored_source);

 private:
  const domain::frame::SparseImage* image_ = nullptr;
  std::optional<ViewImageSkipReason> skip_reason_;
  domain::frame::PinholeCamera camera_;
  const domain::frame::SparseCamera* sparse_camera_ = nullptr;
  const CameraUndistortion* undistortion_ = nullptr;
  std::shared_ptr<const domain::frame::ViewImageSource> stored_source_;
};

class ViewImageOutcome {
 public:
  const std::optional<ViewImageSkipReason>& skip_reason() const;
  void set_skip_reason(const std::optional<ViewImageSkipReason>& skip_reason);
  const domain::frame::OptimizationView& view() const;
  domain::frame::OptimizationView& view();
  void set_view(const domain::frame::OptimizationView& view);
  bool is_undistorted() const;
  void set_is_undistorted(bool is_undistorted);
  bool is_cached() const;
  void set_is_cached(bool is_cached);

 private:
  std::optional<ViewImageSkipReason> skip_reason_;
  domain::frame::OptimizationView view_;
  bool is_undistorted_ = false;
  bool is_cached_ = false;
};

class ViewImageLoadingState {
 public:
  const std::map<std::uint32_t, CameraUndistortion>& undistortions() const;
  std::map<std::uint32_t, CameraUndistortion>& undistortions();
  void set_undistortions(const std::map<std::uint32_t, CameraUndistortion>& undistortions);
  const std::vector<ViewImagePlan>& plans() const;
  std::vector<ViewImagePlan>& plans();
  void set_plans(const std::vector<ViewImagePlan>& plans);
  const std::vector<ViewImageOutcome>& outcomes() const;
  std::vector<ViewImageOutcome>& outcomes();
  void set_outcomes(const std::vector<ViewImageOutcome>& outcomes);

 private:
  std::map<std::uint32_t, CameraUndistortion> undistortions_;
  std::vector<ViewImagePlan> plans_;
  std::vector<ViewImageOutcome> outcomes_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_LOADING_STATE_H_
