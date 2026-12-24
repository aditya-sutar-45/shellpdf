#include "ui_internal.h"
#include <image.h>
#include <ncurses.h>
#include <stdint.h>
#include <string.h>
#include <terminal.h>

void ui_draw_header(const UIState* state) {
  move(0, 0);
  clrtoeol();

  char left[256];
  char right[64];

  snprintf(left, sizeof(left), "shellpdf > %s", state->file_path);
  snprintf(right, sizeof(right), "%.0f%% > Page %d / %d", state->zoom * 100.0f,
           state->current_page + 1, state->total_pages);

  int32_t right_len = (int32_t)strlen(right);
  int32_t right_x = state->terminal_cols - right_len;

  if (right_x < 0) {
    right_x = 0;
  }

  int32_t left_width = right_x > 1 ? right_x - 1 : 0;

  mvaddnstr(0, 0, left, left_width);
  mvaddnstr(0, right_x, right, state->terminal_cols - right_x);
}

void ui_draw_status_bar(const UIState* state) {
  const char* shortcuts = " h/<- Previous  l/-> Next  H/J/K/L Pan  "
                          "+/- Zoom  0 Reset  p Jump  q Quit ";

  int32_t status_bar_row = state->terminal_rows - 1;
  int32_t shortcuts_len = (int32_t)strlen(shortcuts);

  int32_t x = state->terminal_cols - shortcuts_len;
  if (x < 0) {
    x = 0;
  }

  move(status_bar_row, 0);
  clrtoeol();

  attron(A_DIM);
  mvaddnstr(status_bar_row, x, shortcuts, state->terminal_cols - x);
  attroff(A_DIM);
}

int32_t ui_draw_viewport(const UIState* state) {
  WINDOW* viewport = newwin(state->pdf_viewport_rows, state->pdf_viewport_cols,
                            state->pdf_viewport_y, state->pdf_viewport_x);

  if (viewport == NULL) {
    return 1;
  }

  werase(viewport);
  box(viewport, 0, 0);
  wrefresh(viewport);

  delwin(viewport);

  return 0;
}

int32_t ui_draw(const UIState* state, const PageSlot* slot) {
  erase();

  ui_draw_header(state);

  ui_draw_status_bar(state);
  refresh();

  if (ui_draw_viewport(state) != 0) {
    return 1;
  }
  refresh();

  PDFLayout layout;

  if (ui_calculate_pdf_layout(state, slot, &layout) != 0) {
    return 1;
  }
  move(layout.dest_y, layout.dest_x);
  refresh();

  if (terminal_place_image(slot->image_id, UI_PLACEMENT_ID, layout.src_x,
                           layout.src_y, layout.src_width, layout.src_height,
                           layout.dest_cols, layout.dest_rows) != 0) {
    return 1;
  }

  return 0;
}

int32_t ui_update_view(const UIState* state, const PageSlot* slot) {
  if (state == NULL || slot == NULL || slot->image == NULL) {
    return 1;
  }

  ui_draw_header(state);
  ui_draw_status_bar(state);
  refresh();

  PDFLayout layout;

  if (ui_calculate_pdf_layout(state, slot, &layout) != 0) {
    return 1;
  }
  move(layout.dest_y, layout.dest_x);
  refresh();

  if (terminal_place_image(slot->image_id, UI_PLACEMENT_ID, layout.src_x,
                           layout.src_y, layout.src_width, layout.src_height,
                           layout.dest_cols, layout.dest_rows) != 0) {
    return 1;
  }

  return 0;
}
