#include "core/ports/reconstruction/splat_rasterizer.h"

#include <gtest/gtest.h>

#include <memory>

namespace phase::core::ports {

class MarkerCache final : public SplatRasterizerCache {};

TEST(SplatRasterizerForwardResultTest, StartsWithAnEmptyImageAndNoCache) {
  const SplatRasterizerForwardResult result;
  EXPECT_EQ(result.image().red().size(), 0);
  EXPECT_EQ(result.cache(), nullptr);
}

TEST(SplatRasterizerForwardResultTest, KeepsTheFieldsItIsGiven) {
  domain::frame::RenderedImage image;
  image.set_red(Eigen::MatrixXf::Constant(3, 4, 0.5f));
  const std::shared_ptr<const SplatRasterizerCache> cache = std::make_shared<const MarkerCache>();
  SplatRasterizerForwardResult result;
  result.set_image(image);
  result.set_cache(cache);
  EXPECT_EQ(result.image().red().rows(), 3);
  EXPECT_EQ(result.image().red().cols(), 4);
  EXPECT_EQ(result.cache(), cache);
}

TEST(SplatRasterizerForwardResultTest, TakesTheImageInPlaceThroughTheEditAccessor) {
  SplatRasterizerForwardResult result;
  result.image().set_green(Eigen::MatrixXf::Constant(2, 5, 1.0f));
  EXPECT_EQ(result.image().green().rows(), 2);
  EXPECT_EQ(result.image().green().cols(), 5);
}

}  // namespace phase::core::ports
