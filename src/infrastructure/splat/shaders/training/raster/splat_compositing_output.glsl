
void WritePixel(PixelAccumulator accumulator, int x, int y, GpuCompositingParameters parameters) {
  const int plane = parameters.image_width * parameters.image_height;
  const int pixel = x * parameters.image_height + y;
  const float transmittance = accumulator.transmittance;
  precise float red = accumulator.red + transmittance * parameters.background_red;
  precise float green = accumulator.green + transmittance * parameters.background_green;
  precise float blue = accumulator.blue + transmittance * parameters.background_blue;
  precise float alpha = 1.0 - transmittance;
  image_values[pixel] = red;
  image_values[plane + pixel] = green;
  image_values[2 * plane + pixel] = blue;
  image_values[3 * plane + pixel] = alpha;
}
