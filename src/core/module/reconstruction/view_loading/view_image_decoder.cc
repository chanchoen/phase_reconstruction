#include "core/module/reconstruction/view_loading/view_image_decoder.h"

#include <exception>
#include <optional>
#include <utility>

#include "core/geometry/image/pinhole_camera_resolution_converter.h"
#include "core/geometry/image/rgb_image_downsample_calculator_with_area_average.h"
#include "core/geometry/image/rgb_image_undistortion_calculator_with_bilinear.h"
#include "core/io/image/image_orientation_converter.h"

namespace phase::core::module {

ViewImageOutcome ViewImageDecoder::Run(const ViewImagePlan& plan,
                                       const OptimizationViewLoadingOptions& options) {
  try {
    return plan.undistortion() != nullptr ? DecodeUndistortedView(plan, options)
                                          : DecodeView(plan, options);
  } catch (const std::exception&) {
    ViewImageOutcome outcome;
    outcome.set_skip_reason(ViewImageSkipReason::kUnreadableFile);
    return outcome;
  }
}

ViewImageOutcome ViewImageDecoder::DecodeView(const ViewImagePlan& plan,
                                              const OptimizationViewLoadingOptions& options) {
  ViewImageOutcome outcome;
  std::shared_ptr<const domain::frame::RgbImage> codes =
      ReadDownsampledCodes(plan, options, &outcome);
  if (codes == nullptr) {
    return outcome;
  }
  std::shared_ptr<const domain::frame::ViewImageSource> unchanged_source =
      FindUnchangedSource(plan, *codes);
  return CompleteOutcome(plan.camera(), std::move(codes), std::move(unchanged_source), options,
                         std::move(outcome));
}

std::shared_ptr<const domain::frame::ViewImageSource> ViewImageDecoder::FindUnchangedSource(
    const ViewImagePlan& plan, const domain::frame::RgbImage& codes) {
  const std::shared_ptr<const domain::frame::ViewImageSource>& source = plan.stored_source();
  const bool is_unchanged = source != nullptr && source->orientation() == 1 &&
                            codes.width() == source->width() && codes.height() == source->height();
  return is_unchanged ? source : nullptr;
}

std::shared_ptr<const domain::frame::RgbImage> ViewImageDecoder::ReadDownsampledCodes(
    const ViewImagePlan& plan, const OptimizationViewLoadingOptions& options,
    ViewImageOutcome* outcome) {
  std::shared_ptr<const domain::frame::RgbImage> codes = ReadImage(plan, options);
  if (codes == nullptr || !codes->IsValid()) {
    outcome->set_skip_reason(ViewImageSkipReason::kUnreadableFile);
    return nullptr;
  }
  if (codes->width() != plan.camera().width() || codes->height() != plan.camera().height()) {
    outcome->set_skip_reason(ViewImageSkipReason::kSizeMismatch);
    return nullptr;
  }
  if (options.max_long_side() > 0) {
    codes = geometry::RgbImageDownsampleCalculatorWithAreaAverage::Run(std::move(codes),
                                                                       options.max_long_side());
  }
  if (codes == nullptr) {
    outcome->set_skip_reason(ViewImageSkipReason::kUnreadableFile);
  }
  return codes;
}

std::shared_ptr<const domain::frame::RgbImage> ViewImageDecoder::ReadImage(
    const ViewImagePlan& plan, const OptimizationViewLoadingOptions& options) {
  if (plan.stored_source() == nullptr || options.view_image_cache() == nullptr) {
    return nullptr;
  }
  std::shared_ptr<const domain::frame::RgbImage> stored =
      options.view_image_cache()->Read(plan.stored_source());
  if (stored == nullptr || !options.reads_upright() || plan.stored_source()->orientation() == 1) {
    return stored;
  }
  return std::make_shared<const domain::frame::RgbImage>(
      io::ImageOrientationConverter::Run(*stored, plan.stored_source()->orientation()));
}

ViewImageOutcome ViewImageDecoder::DecodeUndistortedView(
    const ViewImagePlan& plan, const OptimizationViewLoadingOptions& options) {
  ViewImageOutcome outcome;
  outcome.set_is_undistorted(true);
  std::shared_ptr<domain::frame::RgbImage> undistorted = UndistortCodes(plan, options, &outcome);
  if (undistorted == nullptr) {
    return outcome;
  }
  return CompleteOutcome(plan.camera(), std::move(undistorted), nullptr, options,
                         std::move(outcome));
}

std::shared_ptr<domain::frame::RgbImage> ViewImageDecoder::UndistortCodes(
    const ViewImagePlan& plan, const OptimizationViewLoadingOptions& options,
    ViewImageOutcome* outcome) {
  const std::shared_ptr<const domain::frame::RgbImage> decoded = ReadImage(plan, options);
  if (decoded == nullptr || !decoded->IsValid()) {
    outcome->set_skip_reason(ViewImageSkipReason::kUnreadableFile);
    return nullptr;
  }
  if (decoded->width() != static_cast<int>(plan.sparse_camera()->width()) ||
      decoded->height() != static_cast<int>(plan.sparse_camera()->height())) {
    outcome->set_skip_reason(ViewImageSkipReason::kSizeMismatch);
    return nullptr;
  }
  std::shared_ptr<domain::frame::RgbImage> undistorted =
      geometry::RgbImageUndistortionCalculatorWithBilinear::Run(
          *decoded, *plan.undistortion()->map(), options.max_long_side());
  if (undistorted == nullptr) {
    outcome->set_skip_reason(ViewImageSkipReason::kUnreadableFile);
  }
  return undistorted;
}

ViewImageOutcome ViewImageDecoder::CompleteOutcome(
    const domain::frame::PinholeCamera& planned_camera,
    std::shared_ptr<const domain::frame::RgbImage> codes,
    std::shared_ptr<const domain::frame::ViewImageSource> unchanged_source,
    const OptimizationViewLoadingOptions& options, ViewImageOutcome outcome) {
  const std::optional<domain::frame::PinholeCamera> camera =
      geometry::PinholeCameraResolutionConverter::Run(planned_camera, codes->width(),
                                                      codes->height());
  if (!camera.has_value()) {
    outcome.set_skip_reason(ViewImageSkipReason::kUnreadableFile);
    return outcome;
  }
  outcome.view().set_camera(*camera);
  outcome.view().image() = MakeImage(std::move(codes), std::move(unchanged_source), options);
  return outcome;
}

domain::frame::ViewImage ViewImageDecoder::MakeImage(
    std::shared_ptr<const domain::frame::RgbImage> codes,
    std::shared_ptr<const domain::frame::ViewImageSource> unchanged_source,
    const OptimizationViewLoadingOptions& options) {
  domain::frame::ViewImage image;
  image.set_width(codes->width());
  image.set_height(codes->height());
  if (options.view_image_cache() == nullptr) {
    image.set_codes(std::move(codes));
    return image;
  }
  image.set_source(
      unchanged_source != nullptr
          ? std::move(unchanged_source)
          : options.view_image_cache()->Adopt(std::move(codes), domain::frame::ViewImageSource()));
  return image;
}

}  // namespace phase::core::module
