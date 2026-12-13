#include <fpdfview.h>
#include <pdf.h>
#include <renderer.h>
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

void render_destroy(RenderedPage* render) {
  if (render == NULL) {
    return;
  }

  FPDFBitmap_Destroy(render->bitmap);
  free(render);
}
