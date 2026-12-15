#ifndef PDF_H
#define PDF_H

#include "fpdfview.h"
#include <stdint.h>

void pdf_init(void);
void pdf_shutdown(void);

typedef struct PDFDocument PDFDocument;

FPDF_DOCUMENT load_document(FPDF_STRING file_path);

PDFDocument* create(FPDF_STRING file_path);
int32_t get_page_count(PDFDocument* pdf);
void pdf_destroy(PDFDocument* pdf);

typedef struct PDFPage PDFPage;

PDFPage* load_pdf_page(PDFDocument* pdf, int32_t page_index);
FPDF_PAGE get_page(PDFPage* pdf_page);
float get_page_width(PDFPage* pdf_page);
float get_page_height(PDFPage* pdf_page);
void page_destroy(PDFPage* pdf_page);

#endif
