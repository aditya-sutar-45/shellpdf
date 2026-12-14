#include <fpdfview.h>
#include <pdf.h>
#include <renderer.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct RenderedPage {
  FPDF_BITMAP bitmap;
  int32_t width;
  int32_t height;
  int32_t stride;
};

RenderedPage* create_page_render(PDFPage* page, int32_t dpi) {
  if (page == NULL) {
    printf("page is null\n");
    return NULL;
  }

  if (dpi <= 0) {
    printf("invalid DPI\n");
    return NULL;
  }

  // we do this because in PDFium for some reason
  // 1 inch = 72 points
  // soo we scale these points according to our dpi
  float scale = (float)dpi / 72;

  int32_t bitmap_width = (int32_t)(get_page_width(page) * scale);
  int32_t bitmap_height = (int32_t)(get_page_height(page) * scale);

  FPDF_BITMAP bitmap = FPDFBitmap_Create(bitmap_width, bitmap_height, 0);
  if (bitmap == NULL) {
    printf("failed to create bitmap\n");
    return NULL;
  }

  FPDFBitmap_FillRect(bitmap, 0, 0, bitmap_width, bitmap_height, 0xFFFFFFFF);

  FPDF_PAGE p = get_page(page);
  if (p == NULL) {
    printf("page is nul\n");
    FPDFBitmap_Destroy(bitmap);
    return NULL;
  }

  FPDF_RenderPageBitmap(bitmap, p, 0, 0, bitmap_width, bitmap_height, 0,
                        FPDF_ANNOT);

  RenderedPage* render = malloc(sizeof(RenderedPage));
  if (render == NULL) {
    printf("failed to allocate memeory to render\n");
    FPDFBitmap_Destroy(bitmap);
    return NULL;
  }

  int32_t stride = FPDFBitmap_GetStride(bitmap);

  render->bitmap = bitmap;
  render->width = bitmap_width;
  render->height = bitmap_height;
  render->stride = stride;

  return render;
}

const unsigned char* get_rendered_pixels(const RenderedPage* render) {
  if (render == NULL) {
    printf("render is NULL\n");
    return NULL;
  }

  const unsigned char* pixels = FPDFBitmap_GetBuffer(render->bitmap);
  if (pixels == NULL) {
    printf("rendered pixels is NULL\n");
    return NULL;
  }

  return pixels;
}

int32_t get_render_width(const RenderedPage* render) {
  if (render == NULL) {
    return 0;
  }

  return render->width;
}

int32_t get_render_height(const RenderedPage* render) {
  if (render == NULL) {
    return 0;
  }

  return render->height;
}

int32_t get_render_stride(const RenderedPage* render) {
  if (render == NULL) {
    return 0;
  }

  return render->stride;
}

int32_t copy_render_to_rgb(const RenderedPage* render,
                           unsigned char** out_pixels, size_t* out_size) {
  if (render == NULL || out_pixels == NULL || out_size == NULL) {
    fprintf(stderr, "invalid renderer arguments\n");
    return 1;
  }

  *out_pixels = NULL;
  *out_size = 0;

  int32_t height = render->height; // number of rows
  int32_t width = render->width;   // number of pixels per row

  int32_t stride = render->stride;

  const unsigned char* pixels = get_rendered_pixels(render);

  if (width <= 0 || height <= 0 || stride <= 0 || pixels == NULL) {
    fprintf(stderr, "invalid rendered image data\n");
    return 1;
  }

  if ((size_t)width > SIZE_MAX / 4 || (size_t)width > SIZE_MAX / 3) {
    fprintf(stderr, "image dimensions too large\n");
    return 1;
  }

  size_t source_row_bytes = (size_t)width * 4;
  if ((size_t)stride < source_row_bytes) {
    fprintf(stderr, "invalid bitmap stride\n");
    return 1;
  }

  size_t output_row_bytes = (size_t)width * 3;
  if ((size_t)height > SIZE_MAX / output_row_bytes) {
    fprintf(stderr, "image size overflow\n");
    return 1;
  }

  size_t total_size = (size_t)width * height * 3;
  unsigned char* rgb = malloc(total_size);
  if (rgb == NULL) {
    fprintf(stderr, "failed to allocate RGB buffer\n");
    return 1;
  }

  for (int32_t r = 0; r < height; r++) {

    // current row = pixels + (r * stride)
    const unsigned char* row = pixels + ((size_t)r * stride);
    unsigned char* rgb_row = rgb + ((size_t)r * output_row_bytes);

    for (int32_t c = 0; c < width; c++) {

      // c = 1 and first row
      // so pixel points to the first pixel + 4 bytes
      // (second pixel as each pixel is 4 bytes long)
      const unsigned char* pixel = row + ((size_t)c * 4);

      // we are using offset because the output pixels have 3 bytes instead of 4
      size_t offset = (size_t)c * 3;

      rgb_row[offset] = pixel[2];     // assigning first byte
      rgb_row[offset + 1] = pixel[1]; // assigning  second byte
      rgb_row[offset + 2] = pixel[0]; // assigning  third byte
    }
  }

  *out_pixels = rgb;
  *out_size = total_size;

  return 0;
}

void render_destroy(RenderedPage* render) {
  if (render == NULL) {
    return;
  }

  FPDFBitmap_Destroy(render->bitmap);
  free(render);
}
