#ifndef RENDERER_H
#define RENDERER_H

#include "pdf.h"
#include <stdint.h>
typedef struct RenderedPage RenderedPage;

RenderedPage* create_page_render(PDFPage* page, int32_t dpi);

const unsigned char* get_rendered_pixels(const RenderedPage* render);
int32_t get_render_width(const RenderedPage* render);
int32_t get_render_height(const RenderedPage* render);
int32_t get_render_stride(const RenderedPage* render);

void render_destroy(RenderedPage* render);

#endif
