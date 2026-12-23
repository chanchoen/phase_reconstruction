#ifndef CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_DECODER_H_
#define CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_DECODER_H_

#include <memory>

#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"
#include "core/module/reconstruction/view_loading/view_image_loading_state.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image.h"

namespace phase::core::module {

class ViewImageDecoder {
 public:
  static ViewImageOutcome Run(const ViewImagePlan& plan,
                              const OptimizationViewLoadingOptions& options);

 private:
  static ViewImageOutcome DecodeView(const ViewImagePlan& plan,
                                     const OptimizationViewLoadingOptions& options);
  static std::shared_ptr<const domain::frame::RgbImage> ReadDownsampledCodes(
      const ViewImagePlan& plan, const OptimizationViewLoadingOptions& options,
      ViewImageOutcome* outcome);
  static std::shared_ptr<const domain::frame::RgbImage> ReadImage(
      const ViewImagePlan& plan, const OptimizationViewLoadingOptions& options);
  static ViewImageOutcome DecodeUndistortedView(const ViewImagePlan& plan,
                                                const OptimizationViewLoadingOptions& options);
  static std::shared_ptr<domain::frame::RgbImage> UndistortCodes(
      const ViewImagePlan& plan, const OptimizationViewLoadingOptions& options,
      ViewImageOutcome* outcome);
  static std::shared_ptr<const domain::frame::ViewImageSource> FindUnchangedSource(
      const ViewImagePlan& plan, const domain::frame::RgbImage& codes);
  static ViewImageOutcome CompleteOutcome(
      const domain::frame::PinholeCamera& planned_camera,
      std::shared_ptr<const domain::frame::RgbImage> codes,
      std::shared_ptr<const domain::frame::ViewImageSource> unchanged_source,
      const OptimizationViewLoadingOptions& options, ViewImageOutcome outcome);
  static domain::frame::ViewImage MakeImage(
      std::shared_ptr<const domain::frame::RgbImage> codes,
      std::shared_ptr<const domain::frame::ViewImageSource> unchanged_source,
      const OptimizationViewLoadingOptions& options);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_DECODER_H_
