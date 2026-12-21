#ifndef UI_INTERNAL_H
#define UI_INTERNAL_H

#include <image.h>
#include <stdint.h>
#include <ui.h>

#define UI_IMAGE_ID 13U
#define UI_PLACEMENT_ID 1U

typedef struct {
  bool running;

  int32_t current_page;
  int32_t total_pages;
  const char* file_path;

  int32_t terminal_rows;
  int32_t terminal_cols;

  int32_t pdf_viewport_x;
  int32_t pdf_viewport_y;
  int32_t pdf_viewport_rows;
  int32_t pdf_viewport_cols;

  float zoom;
  float pan_x;
  float pan_y;
} UIState;

typedef struct {
  int32_t src_x;
  int32_t src_y;
  int32_t src_width;
  int32_t src_height;

  int32_t dest_x;
  int32_t dest_y;
  int32_t dest_rows;
  int32_t dest_cols;
} PDFLayout;

void ui_draw_header(const UIState* state);
void ui_draw_status_bar(const UIState* state);
int32_t ui_draw_viewport(const UIState* state);
int32_t ui_draw(const UIState* state, const EncodedImage* image);
int32_t ui_update_view(const UIState* state, const EncodedImage* image);

int32_t ui_calculate_pdf_layout(const UIState* state, const EncodedImage* image,
                                PDFLayout* layout);
int32_t ui_update_layout(UIState* state);

int32_t ui_read_page_input(const UIState* state, int32_t* input_page_index);

#endif // !UI_INTERNAL_H
