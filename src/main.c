#include <base64.h>
#include <fpdfview.h>
#include <pdf.h>
#include <renderer.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <terminal.h>
#include <unistd.h>

#define TARGET_DPI 96

FPDF_LIBRARY_CONFIG fpdfConfigure() {
  FPDF_LIBRARY_CONFIG config = {0};
  config.version = 2;
  config.m_pUserFontPaths = NULL;
  config.m_pIsolate = NULL;
  config.m_v8EmbedderSlot = 0;

  return config;
}

int main() {
  int32_t status = EXIT_FAILURE;
  int32_t terminal_active = 0;

  PDFDocument* pdf = NULL;
  PDFPage* pdf_page = NULL;
  RenderedPage* render = NULL;

  unsigned char* rgb_pixels = NULL;
  size_t rgb_size = 0;

  char* encoded = NULL;
  size_t encoded_output_size = 0;

  // init PDFium
  FPDF_LIBRARY_CONFIG config = fpdfConfigure();
  FPDF_InitLibraryWithConfig(&config);

  // open the pdf
  FPDF_STRING doc_path =
      "/home/thebottomfragger/projects/personal/shellpdf/pdf/resume.pdf";

  pdf = create(doc_path);
  if (pdf == NULL) {
    fprintf(stderr, "failed to create document\n");
    goto cleanup;
  }

  pdf_page = load_pdf_page(pdf, 0);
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

  if (terminal_init() != 0) {
    fprintf(stderr, "failed to initialize terminal\n");
    goto cleanup;
  }
  terminal_active = 1;
  if (terminal_display_render(encoded, encoded_output_size,
                              get_render_width(render),
                              get_render_height(render)) != 0) {
    fprintf(stderr, "failed to display image\n");
    goto cleanup;
  }

  sleep(3);

  status = EXIT_SUCCESS;

cleanup:
  if (terminal_active) {
    if (terminal_cleanup() != 0) {
      fprintf(stderr, "failed to restore terminal\n");
      status = EXIT_FAILURE;
    }
  }

  free(encoded);
  free(rgb_pixels);

  render_destroy(render);
  page_destroy(pdf_page);
  pdf_destroy(pdf);

  FPDF_DestroyLibrary();

  return status;
}
