#include <base64.h>
#include <fpdfview.h>
#include <image.h>
#include <pdf.h>
#include <renderer.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <terminal.h>
#include <ui.h>

#define TARGET_DPI 144

int main() {
  int32_t status = EXIT_FAILURE;
  int32_t ui_active = 0;

  PDFDocument* pdf = NULL;
  PDFPage* pdf_page = NULL;
  RenderedPage* render = NULL;

  unsigned char* rgb_pixels = NULL;
  size_t rgb_size = 0;

  char* encoded = NULL;
  size_t encoded_output_size = 0;

  // init PDFium
  pdf_init();

  // open the pdf
  FPDF_STRING doc_path =
      "/home/thebottomfragger/projects/personal/shellpdf/pdf/panel_uds.pdf";

  pdf = create(doc_path);
  if (pdf == NULL) {
    fprintf(stderr, "failed to create document\n");
    goto cleanup;
  }

  int32_t current_page = 39;
  pdf_page = load_pdf_page(pdf, current_page);
  if (pdf_page == NULL) {
    fprintf(stderr, "could not load page\n");
    goto cleanup;
  }

  render = create_page_render(pdf_page, TARGET_DPI);
  if (render == NULL) {
    fprintf(stderr, "failed to render page\n");
    goto cleanup;
  }

  if (copy_render_to_rgb(render, &rgb_pixels, &rgb_size) != 0) {
    fprintf(stderr, "failed to convert rendered page to RGB\n");
    goto cleanup;
  }

  encoded = base64_encoder(rgb_pixels, rgb_size, &encoded_output_size);
  if (encoded == NULL) {
    fprintf(stderr, "Base64 encoding failed\n");
    goto cleanup;
  }

  EncodedImage image = {.data = encoded,
                        .size = encoded_output_size,
                        .width = get_render_width(render),
                        .height = get_render_height(render)};

  if (ui_init() != 0) {
    fprintf(stderr, "failed to initialize terminal\n");
    goto cleanup;
  }
  ui_active = 1;
  if (ui_run(&image, current_page, get_page_count(pdf)) != 0) {
    fprintf(stderr, "failed to run the tui\n");
    goto cleanup;
  }

  status = EXIT_SUCCESS;

cleanup:
  if (ui_active) {
    ui_cleanup();
  }

  free(encoded);
  free(rgb_pixels);

  render_destroy(render);
  page_destroy(pdf_page);
  pdf_destroy(pdf);
  pdf_shutdown();

  return status;
}
