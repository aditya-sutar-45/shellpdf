#include <exporter.h>
#include <fpdfview.h>
#include <pdf.h>
#include <renderer.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define TARGET_DPI 144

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

  printf("loaded the document.\n");
  printf("pages in doc: %d\n", get_page_count(pdf));

  PDFPage* pdf_page = load_pdf_page(pdf, 0);
  if (pdf_page == NULL) {
    printf("could not load page\n");

    pdf_destroy(pdf);
    FPDF_DestroyLibrary();

    return EXIT_FAILURE;
  }
  float page_width = get_page_width(pdf_page);
  float page_height = get_page_height(pdf_page);

  printf("width = %.1f; height = %.1f\n", page_width, page_height);

  RenderedPage* render = create_page_render(pdf_page, TARGET_DPI);
  if (render == NULL) {
    page_destroy(pdf_page);
    pdf_destroy(pdf);

    FPDF_DestroyLibrary();
    return EXIT_FAILURE;
  }

  if (export_PPM(render, "./out/page.ppm") == 1) {
    printf("could not export .ppm image");

    render_destroy(render);
    page_destroy(pdf_page);
    pdf_destroy(pdf);

    FPDF_DestroyLibrary();
    return 1;
  }

  render_destroy(render);
  page_destroy(pdf_page);
  pdf_destroy(pdf);

  FPDF_DestroyLibrary();

  return 0;
}
