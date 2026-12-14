#include <exporter.h>
#include <renderer.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int32_t export_PPM(const unsigned char* rgb_pixels, size_t rgb_size,
                   int32_t width, int32_t height, const char* output_path) {

  if (rgb_pixels == NULL || output_path == NULL || width <= 0 || height <= 0) {
    fprintf(stderr, "invalid exporter arguments\n");
    return 1;
  }

  // Calculate expected RGB buffer size.
  if ((size_t)width > SIZE_MAX / 3) {
    fprintf(stderr, "image dimensions too large\n");
    return 1;
  }

  size_t output_row_bytes = (size_t)width * 3;

  if ((size_t)height > SIZE_MAX / output_row_bytes) {
    fprintf(stderr, "image size overflow\n");
    return 1;
  }

  size_t expected_size = output_row_bytes * (size_t)height;

  if (rgb_size != expected_size) {
    fprintf(stderr, "RGB buffer size mismatch\n");
    return 1;
  }

  FILE* img = fopen(output_path, "wb");

  if (img == NULL) {
    perror(output_path);
    return 1;
  }

  int32_t status = 0;

  // Write PPM header.
  if (fprintf(img, "P6\n%d %d\n255\n", width, height) < 0) {
    fprintf(stderr, "failed to write PPM header\n");
    status = 1;
  }

  // Write the entire RGB buffer.
  if (status == 0 && fwrite(rgb_pixels, 1, rgb_size, img) != rgb_size) {
    fprintf(stderr, "failed to write RGB data\n");
    status = 1;
  }

  if (fclose(img) == EOF) {
    fprintf(stderr, "error closing image file\n");
    status = 1;
  }

  return status;
}
