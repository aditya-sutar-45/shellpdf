#include <exporter.h>
#include <renderer.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int32_t export_PPM(const RenderedPage* render, const char* output_path) {
  if (render == NULL || output_path == NULL) {
    fprintf(stderr, "invalid exporter arguments\n");
    return 1;
  }

  int32_t height = get_render_height(render);
  int32_t width = get_render_width(render);
  int32_t stride = get_render_stride(render);
  const unsigned char* pixels = get_rendered_pixels(render);

  if (pixels == NULL || width <= 0 || height <= 0 || stride <= 0) {
    fprintf(stderr, "invalid rendered image data\n");
    return 1;
  }

  FILE* img = fopen(output_path, "wb");
  if (img == NULL) {
    perror(output_path);
    return 1;
  }

  fprintf(img, "P6\n%d %d\n255\n", width, height);

  for (int32_t r = 0; r < height; r++) {
    const unsigned char* row = pixels + (r * stride);
    for (int32_t c = 0; c < width; c++) {
      const unsigned char* pixel = row + (c * 4);

      unsigned char rgb[3];
      rgb[0] = pixel[2];
      rgb[1] = pixel[1];
      rgb[2] = pixel[0];

      size_t fw = fwrite(rgb, 1, 3, img);
      if (fw != 3) {
        printf("incorrect write\n");
        fclose(img);
        return 1;
      }
    }
  }

  if (fclose(img) == EOF) {
    printf("error closing image file\n");
    return 1;
  }

  return 0;
}
