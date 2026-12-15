#include <base64.h>
#include <fpdfview.h>
#include <pdf.h>
#include <renderer.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <terminal.h>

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
  FPDF_LIBRARY_CONFIG config = fpdfConfigure();
  FPDF_InitLibraryWithConfig(&config);
  FPDF_STRING doc_path =
      "/home/thebottomfragger/projects/personal/shellpdf/pdf/resume.pdf";

  PDFDocument* pdf = create(doc_path);
  if (pdf == NULL) {
    printf("failed to create document\n");
    FPDF_DestroyLibrary();
    return EXIT_FAILURE;
  }

  PDFPage* pdf_page = load_pdf_page(pdf, 0);
  if (pdf_page == NULL) {
    printf("could not load page\n");
    pdf_destroy(pdf);
    FPDF_DestroyLibrary();
    return EXIT_FAILURE;
  }

  RenderedPage* render = create_page_render(pdf_page, TARGET_DPI);
  if (render == NULL) {
    page_destroy(pdf_page);
    pdf_destroy(pdf);
    FPDF_DestroyLibrary();
    return EXIT_FAILURE;
  }

  unsigned char* rgb_pixels = NULL;
  size_t rgb_size = 0;

  if (copy_render_to_rgb(render, &rgb_pixels, &rgb_size) != 0) {

    fprintf(stderr, "failed to convert rendered page to RGB\n");

    render_destroy(render);
    page_destroy(pdf_page);
    pdf_destroy(pdf);
    FPDF_DestroyLibrary();

    return EXIT_FAILURE;
  }

  size_t encoded_output_size = 0;
  char* encoded = base64_encoder(rgb_pixels, rgb_size, &encoded_output_size);
  if (encoded == NULL) {
    free(rgb_pixels);
    render_destroy(render);
    page_destroy(pdf_page);
    pdf_destroy(pdf);
    FPDF_DestroyLibrary();
  }

  int32_t status = terminal_display_render(encoded, encoded_output_size,
                                           get_render_width(render),
                                           get_render_height(render));

  free(encoded);

  if (status != 0) {
    fprintf(stderr, "terminal image transmission failed\n");
    free(rgb_pixels);
    render_destroy(render);
    page_destroy(pdf_page);
    pdf_destroy(pdf);
    FPDF_DestroyLibrary();
    return EXIT_FAILURE;
  }

  free(rgb_pixels);
  render_destroy(render);
  page_destroy(pdf_page);
  pdf_destroy(pdf);
  FPDF_DestroyLibrary();

  return 0;
}
