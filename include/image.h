#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
  const char* data;
  size_t size;
  int32_t width;
  int32_t height;
} EncodedImage;

#endif // !IMAGE_H
