#ifndef EXPORTER_H
#define EXPORTER_H

#include <renderer.h>
#include <stdint.h>

/*
if (export_PPM(rgb_pixels, rgb_size, get_render_width(render),
               get_render_height(render), "./out/page.ppm") == 1) {
  printf("could not export .ppm image");
  render_destroy(render);
  page_destroy(pdf_page);
  pdf_destroy(pdf);
  FPDF_DestroyLibrary();
  return EXIT_FAILURE;
}
*/

int32_t export_PPM(const unsigned char* rgb_pixels, size_t rgb_size,
                   int32_t width, int32_t height, const char* output_path);

#endif
