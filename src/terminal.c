#include <renderer.h>
#include <stdio.h>

int32_t terminal_display_image(const RenderedPage* render) {
  if (render == NULL) {
    fprintf(stderr, "RenderedPage is NULL");
    return 1;
  }

  return 0;
}
