#ifndef IMAGE_H
#define IMAGE_H

#include "pdf.h"
#include <stddef.h>
#include <stdint.h>

typedef struct {
  char* data;
  size_t size;
  int32_t width;
  int32_t height;
} EncodedImage;

EncodedImage* get_image_from_pdf(PDFDocument* pdf, int32_t page_index,
                                 int32_t dpi);

void destroy_encoded_image(EncodedImage* image);

#endif // !IMAGE_H
