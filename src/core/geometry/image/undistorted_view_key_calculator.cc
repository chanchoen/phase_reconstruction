#include "core/geometry/image/undistorted_view_key_calculator.h"

#include <locale>
#include <sstream>

namespace phase::core::geometry {

std::string UndistortedViewKeyCalculator::Run(const domain::frame::SparseCamera& camera,
                                              const UndistortedPinholeIntrinsics& intrinsics,
                                              int max_long_side) {
  std::ostringstream key;
  key.imbue(std::locale::classic());
  key.precision(kKeyPrecision_);
  key << "phase undistorted view v1\ncamera " << static_cast<int>(camera.model()) << ' '
      << camera.width() << ' ' << camera.height();
  for (const auto& value : camera.params()) {
    key << ' ' << value;
  }
  const domain::frame::PinholeCamera& pinhole = intrinsics.camera();
  key << "\npinhole " << pinhole.fx() << ' ' << pinhole.fy() << ' ' << pinhole.cx() << ' '
      << pinhole.cy() << "\ncrop " << UndistortedPinholeIntrinsicsCalculator::kCropRule_
      << "\nfilter bilinear\nmax_long_side " << max_long_side << '\n';
  return key.str();
}

}  // namespace phase::core::geometry
