#include <fpdfview.h>
#include <pdf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

static FPDF_LIBRARY_CONFIG fpdf_configure(void) {
  FPDF_LIBRARY_CONFIG config = {0};
  config.version = 2;
  config.m_pUserFontPaths = NULL;
  config.m_pIsolate = NULL;
  config.m_v8EmbedderSlot = 0;

  return config;
}

void pdf_init(void) {
  FPDF_LIBRARY_CONFIG config = fpdf_configure();
  FPDF_InitLibraryWithConfig(&config);
}

void pdf_shutdown(void) { FPDF_DestroyLibrary(); }

struct PDFDocument {
  FPDF_DOCUMENT document;
  int32_t page_count;
  char* file_path;
};

struct PDFPage {
  FPDF_PAGE page;
  int32_t page_index;
  float width;
  float height;
};

PDFDocument* create(const char* file_path) {
  if (file_path == NULL) {
    return NULL;
  }

  FPDF_DOCUMENT doc = load_document(file_path);
  if (doc == NULL) {
    return NULL;
  }

  int32_t page_count = FPDF_GetPageCount(doc);

  PDFDocument* pdf = malloc(sizeof(PDFDocument));
  if (pdf == NULL) {
    FPDF_CloseDocument(doc);
    return NULL;
  }

  pdf->document = doc;
  pdf->page_count = page_count;

  pdf->file_path = malloc(strlen(file_path) + 1);
  if (pdf->file_path == NULL) {
    FPDF_CloseDocument(doc);
    return NULL;
  }
  strcpy(pdf->file_path, file_path);
  return pdf;
}

int32_t get_page_count(PDFDocument* pdf) {
  if (pdf == NULL) {
    return 0;
  }

  return pdf->page_count;
}

const char* get_pdf_filepath(PDFDocument* pdf) {
  if (pdf == NULL) {
    return NULL;
  }

  return pdf->file_path;
}

void pdf_destroy(PDFDocument* pdf) {
  if (pdf == NULL) {
    return;
  }

  free(pdf->file_path);
  FPDF_CloseDocument(pdf->document);
  free(pdf);
}

PDFPage* load_pdf_page(PDFDocument* pdf, int32_t page_index) {
  if (pdf == NULL) {
    printf("pdf is NULL");
    return NULL;
  }

  if (page_index < 0 || page_index >= get_page_count(pdf)) {
    printf("invalid page_index: %d\n", page_index);
    return NULL;
  }

  FPDF_PAGE p = FPDF_LoadPage(pdf->document, page_index);
  if (p == NULL) {
    printf("failed to load page\n");
    return NULL;
  }

  float page_width = FPDF_GetPageWidthF(p);
  float page_height = FPDF_GetPageHeightF(p);

  PDFPage* pdf_page = malloc(sizeof(PDFPage));
  if (pdf_page == NULL) {
    FPDF_ClosePage(p);
    return NULL;
  }

  pdf_page->page = p;
  pdf_page->page_index = page_index;
  pdf_page->width = page_width;
  pdf_page->height = page_height;

  return pdf_page;
}

FPDF_PAGE get_page(PDFPage* pdf_page) {
  if (pdf_page == NULL) {
    return NULL;
  }

  return pdf_page->page;
}

float get_page_width(PDFPage* pdf_page) {
  if (pdf_page == NULL) {
    return 0;
  }

  return pdf_page->width;
}

float get_page_height(PDFPage* pdf_page) {
  if (pdf_page == NULL) {
    return 0;
  }

  return pdf_page->height;
}

void page_destroy(PDFPage* pdf_page) {
  if (pdf_page == NULL) {
    return;
  }

  FPDF_ClosePage(pdf_page->page);
  free(pdf_page);
}

FPDF_DOCUMENT load_document(FPDF_STRING file_path) {
  FPDF_DOCUMENT doc = FPDF_LoadDocument(file_path, NULL);
  if (!doc) {
    unsigned long err = FPDF_GetLastError();
    fprintf(stderr, "load pdf docs failed: ");
    switch (err) {
    case FPDF_ERR_SUCCESS:
      fprintf(stderr, "Success");
      break;
    case FPDF_ERR_UNKNOWN:
      fprintf(stderr, "Unknown error");
      break;
    case FPDF_ERR_FILE:
      fprintf(stderr, "File not found or could not be opened");
      break;
    case FPDF_ERR_FORMAT:
      fprintf(stderr, "File not in PDF format or corrupted");
      break;
    case FPDF_ERR_PASSWORD:
      fprintf(stderr, "Password required or incorrect password");
      break;
    case FPDF_ERR_SECURITY:
      fprintf(stderr, "Unsupported security scheme");
      break;
    case FPDF_ERR_PAGE:
      fprintf(stderr, "Page not found or content error");
      break;
    default:
      fprintf(stderr, "Unknown error %lu", err);
    }
    fprintf(stderr, ".\n");
    return NULL;
  }

  return doc;
}
