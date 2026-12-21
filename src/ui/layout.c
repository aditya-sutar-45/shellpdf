#include "ui_internal.h"
#include <image.h>
#include <terminal.h>

static void clamp_pan_values(float* pan_x, float* pan_y) {
  if (pan_x == NULL || pan_y == NULL) {
    return;
  }

  if (*pan_y < -1.0f) {
    *pan_y = -1.0f;
  }
  if (*pan_y > 1.0f) {
    *pan_y = 1.0f;
  }
  if (*pan_x < -1.0f) {
    *pan_x = -1.0f;
  }
  if (*pan_x > 1.0f) {
    *pan_x = 1.0f;
  }
}

int32_t ui_calculate_pdf_layout(const UIState* state, const EncodedImage* image,
                                PDFLayout* layout) {
  if (state == NULL || image == NULL || layout == NULL || image->width <= 0 ||
      image->height <= 0 || state->zoom <= 0.0f) {
    return 1;
  }

  int32_t available_cols = state->pdf_viewport_cols - 2;
  int32_t available_rows = state->pdf_viewport_rows - 2;

  if (available_cols <= 0 || available_rows <= 0) {
    return 1;
  }

  int32_t cell_width;
  int32_t cell_height;

  if (terminal_get_cell_pixel_size(&cell_width, &cell_height) != 0) {
    return 1;
  }

  double viewport_aspect = ((double)available_cols * cell_width) /
                           ((double)available_rows * cell_height);

  layout->src_x = 0;
  layout->src_y = 0;
  layout->src_width = image->width;
  layout->src_height = image->height;

  layout->dest_rows = available_rows;

  // Calculate zoom.
  if (state->zoom > 1.0f) {
    layout->src_height = (int32_t)(image->height / state->zoom);

    if (layout->src_height < 1) {
      layout->src_height = 1;
    }

    layout->src_width = (int32_t)(layout->src_height * viewport_aspect);

    if (layout->src_width > image->width) {
      layout->src_width = image->width;
    }

    if (layout->src_width < 1) {
      layout->src_width = 1;
    }

    /*
    layout->src_x = (image->width - layout->src_width) / 2;
    layout->src_y = (image->height - layout->src_height) / 2;
    */

    float pan_x = state->pan_x;
    float pan_y = state->pan_y;

    clamp_pan_values(&pan_x, &pan_y);

    int32_t max_x = image->width - layout->src_width;
    int32_t max_y = image->height - layout->src_height;

    // Calculate crop position.
    layout->src_x = (int32_t)(max_x * (pan_x + 1.0f) / 2.0f);
    layout->src_y = (int32_t)(max_y * (pan_y + 1.0f) / 2.0f);

  } else if (state->zoom < 1.0f) {
    layout->dest_rows = (int32_t)(available_rows * state->zoom);

    if (layout->dest_rows < 1) {
      layout->dest_rows = 1;
    }
  }

  // Calculate the source dimensions in terminal cells.
  int32_t source_cols;
  int32_t source_rows;

  if (terminal_pixels_to_cells(layout->src_width, layout->src_height,
                               &source_cols, &source_rows) != 0) {
    return 1;
  }

  // Calculate destination width while preserving aspect ratio.
  int32_t dest_cols =
      (int32_t)(((int64_t)source_cols * layout->dest_rows + source_rows - 1) /
                source_rows);

  // Keep the image within the viewport horizontally.
  if (dest_cols > available_cols) {
    layout->dest_rows =
        (int32_t)(((int64_t)available_cols * source_rows) / source_cols);

    if (layout->dest_rows < 1) {
      return 1;
    }

    dest_cols =
        (int32_t)(((int64_t)source_cols * layout->dest_rows + source_rows - 1) /
                  source_rows);
  }

  layout->dest_cols = dest_cols;
  // Center the image inside the viewport.
  layout->dest_x =
      state->pdf_viewport_x + 1 + (available_cols - layout->dest_cols) / 2;

  layout->dest_y =
      state->pdf_viewport_y + 1 + (available_rows - layout->dest_rows) / 2;

  return 0;
}

int32_t ui_update_layout(UIState* state) {
  getmaxyx(stdscr, state->terminal_rows, state->terminal_cols);

  if (state->terminal_cols < 5 || state->terminal_rows < 6) {
    return 1;
  }

  state->pdf_viewport_x = 1;
  state->pdf_viewport_y = 1;
  state->pdf_viewport_cols = state->terminal_cols - 1;
  state->pdf_viewport_rows = state->terminal_rows - 2;

  return 0;
}
