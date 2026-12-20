#ifndef PDF_H
#define PDF_H

#include "fpdfview.h"
#include <stdint.h>
#include <sys/stat.h>
#include <sys/types.h>

void pdf_init(void);
void pdf_shutdown(void);

typedef struct PDFDocument PDFDocument;

FPDF_DOCUMENT load_document(FPDF_STRING file_path);

PDFDocument* create(const char* file_path);
int32_t get_page_count(PDFDocument* pdf);
const char* get_pdf_filepath(PDFDocument* pdf);
void pdf_destroy(PDFDocument* pdf);

typedef struct PDFPage PDFPage;

PDFPage* load_pdf_page(PDFDocument* pdf, int32_t page_index);
FPDF_PAGE get_page(PDFPage* pdf_page);
float get_page_width(PDFPage* pdf_page);
float get_page_height(PDFPage* pdf_page);
void page_destroy(PDFPage* pdf_page);

#endif
