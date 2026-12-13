#include <fpdfview.h>
#include <pdf.h>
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

int exportPPM(FPDF_BITMAP bitmap, const char* filename) {
  FILE* img = fopen(filename, "wb");
  if (img == NULL) {
    printf("could not open file\n");
    return 1;
  }

  int height = FPDFBitmap_GetHeight(bitmap);
  int width = FPDFBitmap_GetWidth(bitmap);

  fprintf(img, "P6\n%d %d\n255\n", width, height);

  const unsigned char* pixels = FPDFBitmap_GetBuffer(bitmap);
  if (pixels == NULL) {
    printf("could not get bitmap buffer\n");
    fclose(img);
    return 1;
  }

  int stride = FPDFBitmap_GetStride(bitmap);

  for (int r = 0; r < height; r++) {
    const unsigned char* row = pixels + (r * stride);
    for (int c = 0; c < width; c++) {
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

  // 1 inch = 72 points
  float scale = (float)TARGET_DPI / 72;

  int bitmap_width = (int)(page_width * scale);
  int bitmap_height = (int)(page_height * scale);

  FPDF_BITMAP bitmap = FPDFBitmap_Create(bitmap_width, bitmap_height, 0);
  if (bitmap == NULL) {
    printf("could not get bitmap\n");
    page_destroy(pdf_page);
    pdf_destroy(pdf);
    FPDF_DestroyLibrary();
    return 1;
  }

  FPDFBitmap_FillRect(bitmap, 0, 0, bitmap_width, bitmap_height, 0xFFFFFFFF);

  FPDF_PAGE page = get_page(pdf_page);
  FPDF_RenderPageBitmap(bitmap, page, 0, 0, bitmap_width, bitmap_height, 0,
                        FPDF_ANNOT);

  if (exportPPM(bitmap, "./out/page.ppm") == 1) {
    printf("could not export .ppm image");
    FPDFBitmap_Destroy(bitmap);

    page_destroy(pdf_page);
    pdf_destroy(pdf);

    FPDF_DestroyLibrary();
    return 1;
  }

  FPDFBitmap_Destroy(bitmap);
  page_destroy(pdf_page);
  pdf_destroy(pdf);
  FPDF_DestroyLibrary();

  return 0;
}
