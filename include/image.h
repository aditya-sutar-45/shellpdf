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

uint32_t generate_image_id();

void destroy_encoded_image(EncodedImage* image);

typedef struct {
  EncodedImage* image;
  uint32_t image_id;
} PageSlot;

void init_page_slots(PageSlot* buffer);

#endif // !IMAGE_H
