#include <exporter.h>
#include <renderer.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int32_t export_PPM(const RenderedPage* render, const char* output_path) {
  int32_t status = 0;

  if (render == NULL || output_path == NULL) {
    fprintf(stderr, "invalid exporter arguments\n");
    return 1;
  }

  int32_t height = get_render_height(render); // number of rows
  int32_t width = get_render_width(render);   // number of pixels per row

  // stride is the number of BYTES between consicutive rows
  int32_t stride = get_render_stride(render);
  size_t source_row_bytes = (size_t)width * 4;
  if ((size_t)stride < source_row_bytes) {
    fprintf(stderr, "invalid bitmap stride\n");
    return 1;
  }

  // this points to the begining of PDFium's pixel buffer
  // each pixel in this is 4 bytes long (B, G, R, X)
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

  if (fprintf(img, "P6\n%d %d\n255\n", width, height) < 0) {
    fprintf(stderr, "failed to write PPM header\n");
    fclose(img);
    return 1;
  }

  // each pixel in output PPM requires 3 bytes (R, G, B)
  // therfore we multiply width (num of pixels per row) with the bytes per
  // pixels for our PPM
  size_t output_row_bytes = (size_t)width * 3;
  unsigned char* rgb_row = malloc(output_row_bytes);
  if (rgb_row == NULL) {
    fprintf(stderr, "could not allocate bytes to rgb_row\n");
    fclose(img);
    return 1;
  }

  for (int32_t r = 0; r < height && status == 0; r++) {

    // current row = pixels + (r * stride)
    const unsigned char* row = pixels + (r * stride);

    for (int32_t c = 0; c < width; c++) {

      // c = 1 and first row
      // so pixel points to the first pixel + 4 bytes
      // (second pixel as each pixel is 4 bytes long)
      const unsigned char* pixel = row + ((size_t)c * 4);

      // we are using offset because the output pixels have 3 bytes instead of 4
      size_t offset = (size_t)c * 3;

      rgb_row[offset] = pixel[2];     // assigning first byte
      rgb_row[offset + 1] = pixel[1]; // assigning  second byte
      rgb_row[offset + 2] = pixel[0]; // assigning  third byte
    }

    if (fwrite(rgb_row, 1, output_row_bytes, img) != output_row_bytes) {
      fprintf(stderr, "failed to write image row\n");
      status = 1;
    }
  }

  if (fclose(img) == EOF) {
    printf("error closing image file\n");
    status = 1;
  }
  free(rgb_row);

  return status;
}
