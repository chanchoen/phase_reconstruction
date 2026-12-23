#include "core/io/image/unreadable_view_image_text_converter.h"

#include <gtest/gtest.h>

#include <string>

#include "domain/frame/view_image_source.h"

namespace phase::core::io {

TEST(UnreadableViewImageTextConverter, NamesTheImageAndTheWayOut) {
  domain::frame::ViewImageSource source;
  source.set_width(640);
  source.set_height(480);
  const std::string message = UnreadableViewImageTextConverter::Run(source);
  EXPECT_NE(message.find("640 x 480"), std::string::npos) << message;
  EXPECT_NE(message.find("Pose Solve"), std::string::npos) << message;
}

}  // namespace phase::core::io
