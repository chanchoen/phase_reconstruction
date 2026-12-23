#include "core/module/input/source_frame_description_converter.h"

#include <gtest/gtest.h>

namespace phase::core::module {

TEST(SourceFrameDescriptionConverterTest, NamesTheSizeTheFrameHasInTheVideo) {
  domain::frame::SourceFrame frame;
  frame.set_source_width(3840);
  frame.set_source_height(2160);
  const domain::frame::ViewImageSource description = SourceFrameDescriptionConverter::Run(frame);
  EXPECT_EQ(description.decoded_width(), 3840);
  EXPECT_EQ(description.decoded_height(), 2160);
  EXPECT_EQ(description.orientation(), 1);
}

}  // namespace phase::core::module
