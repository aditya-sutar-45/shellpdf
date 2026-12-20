#include <errno.h>
#include <image.h>
#include <ncurses.h>
#include <pdf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <terminal.h>
#include <ui.h>
#include <unistd.h>

struct UIState {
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
};

struct PDFLayout {
  int32_t src_x;
  int32_t src_y;
  int32_t src_width;
  int32_t src_height;

  int32_t dest_x;
  int32_t dest_y;
  int32_t dest_rows;
  int32_t dest_cols;
};

static int32_t ui_read_page_input(const UIState* state,
                                  int32_t* input_page_index) {
  char input[12] = {0};
  size_t len = 0;

  int32_t prompt_row = state->terminal_rows - 1;

  mvprintw(prompt_row, 0, "Go to page: ");
  refresh();

  while (true) {
    int32_t ch = getch();

    // Cancel with Escape
    if (ch == 27) {
      return 1;
    }

    // Submit with Enter
    if (ch == '\n' || ch == '\r' || ch == KEY_ENTER) {
      if (len == 0) {
        return 1;
      }

      errno = 0;
      char* end;
      long page = strtol(input, &end, 10);

      if (errno != 0 || *end != '\0' || page < 1 || page > state->total_pages) {
        return 1;
      }

      *input_page_index = (int32_t)(page - 1);
      return 0;
    }

    // Handle backspace
    if (ch == KEY_BACKSPACE || ch == 127 || ch == '\b') {
      if (len > 0) {
        input[--len] = '\0';
      }
    }
    // Accept digits
    else if (ch >= '0' && ch <= '9' && len < sizeof(input) - 1) {
      input[len++] = (char)ch;
      input[len] = '\0';
    }

    mvprintw(prompt_row, 0, "Go to page: %s", input);
    clrtoeol();
    refresh();
  }
}
static int32_t next_page(EncodedImage** image, PDFDocument* pdf,
                         int32_t* current_page, int32_t total_pages) {
  if (image == NULL || *image == NULL || pdf == NULL || current_page == NULL) {
    return 1;
  }

  if (*current_page >= total_pages - 1) {
    return 0;
  }

  int32_t next = *current_page + 1;

  EncodedImage* next_image = get_image_from_pdf(pdf, next, 144);
  if (next_image == NULL) {
    return 1;
  }

  destroy_encoded_image(*image);

  *image = next_image;
  *current_page = next;

  return 0;
}

static int32_t previous_page(EncodedImage** image, PDFDocument* pdf,
                             int32_t* current_page) {
  if (image == NULL || *image == NULL || pdf == NULL || current_page == NULL) {
    return 1;
  }

  if (*current_page <= 0) {
    return 0;
  }

  int32_t prev_page = *current_page - 1;

  EncodedImage* prev_image = get_image_from_pdf(pdf, prev_page, 144);
  if (prev_image == NULL) {
    return 1;
  }

  destroy_encoded_image(*image);

  *image = prev_image;
  *current_page = prev_page;

  return 0;
}

static bool zoom_in(float* zoom) {
  if (*zoom >= 4.0f) {
    return false;
  }
  *zoom *= 1.25f;
  if (*zoom > 4.0f) {
    *zoom = 4.0f;
  }

  return true;
}

static bool zoom_out(float* zoom) {
  if (*zoom <= 0.25f) {
    return false;
  }
  *zoom /= 1.25f;
  if (*zoom < 0.25f) {
    *zoom = 0.25f;
  }

  return true;
}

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

static bool pan_left(float* pan_x) {
  if (pan_x == NULL || *pan_x <= -1.0f) {
    return false;
  }
  *pan_x -= 0.4f;
  if (*pan_x < -1.0f) {
    *pan_x = -1.0f;
  }

  return true;
}

static bool pan_right(float* pan_x) {
  if (pan_x == NULL || *pan_x >= 1.0f) {
    return false;
  }
  *pan_x += 0.4f;
  if (*pan_x > 1.0f) {
    *pan_x = 1.0f;
  }

  return true;
}

static bool pan_up(float* pan_y) {
  if (pan_y == NULL || *pan_y <= -1.0f) {
    return false;
  }
  *pan_y -= 0.4f;
  if (*pan_y < -1.0f) {
    *pan_y = -1.0f;
  }

  return true;
}

static bool pan_down(float* pan_y) {
  if (pan_y == NULL || *pan_y >= 1.0f) {
    return false;
  }
  *pan_y += 0.4f;
  if (*pan_y > 1.0f) {
    *pan_y = 1.0f;
  }
  return true;
}

static int32_t ui_calculate_pdf_layout(const UIState* state,
                                       const EncodedImage* image,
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

static void ui_draw_header(const UIState* state) {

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

static void ui_draw_status_bar(const UIState* state) {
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

static int32_t ui_draw_viewport(const UIState* state) {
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

static int32_t ui_update_layout(UIState* state) {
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

static int32_t ui_draw(const UIState* state, const EncodedImage* image) {
  terminal_clear_images();
  erase();

  ui_draw_header(state);

  ui_draw_status_bar(state);
  refresh();

  if (ui_draw_viewport(state) != 0) {
    return 1;
  }
  refresh();

  PDFLayout layout;

  if (ui_calculate_pdf_layout(state, image, &layout) != 0) {
    return 1;
  }
  move(layout.dest_y, layout.dest_x);
  refresh();

  if (terminal_display_render(image, layout.src_x, layout.src_y,
                              layout.src_width, layout.src_height,
                              layout.dest_cols, layout.dest_rows) != 0) {
    return 1;
  }

  return 0;
}

int32_t ui_init(void) {
  if (initscr() == NULL) {
    return 1;
  }

  cbreak(); // get keyboard input without waiting for Enter
  noecho();
  keypad(stdscr, TRUE);
  curs_set(0);

  return 0;
}

int32_t ui_run(PDFDocument* pdf, int32_t initial_page) {
  if (pdf == NULL) {
    return 1;
  }

  int32_t total_pages = get_page_count(pdf);
  if (initial_page < 0 || initial_page >= total_pages) {
    return 1;
  }

  erase();
  move(0, 0);
  refresh();

  int32_t status = EXIT_FAILURE;
  EncodedImage* image = NULL;
  const char* file_path = get_pdf_filepath(pdf);

  UIState state = {
      .running = true,
      .current_page = initial_page,
      .total_pages = total_pages,
      .zoom = 1.0f,
      .pan_x = 0.0f,
      .pan_y = 0.0f,

      .file_path = file_path,
  };

  if (ui_update_layout(&state) != 0) {
    goto cleanup;
  }

  image = get_image_from_pdf(pdf, initial_page, 144);
  if (image == NULL) {
    goto cleanup;
  }

  if (ui_draw(&state, image) != 0) {
    fprintf(stderr, "failed to draw\n");
    goto cleanup;
  }

  while (state.running) {
    int32_t ch = getch();

    switch (ch) {
    case 'p': {
      int32_t target_page;
      if (ui_read_page_input(&state, &target_page) != 0) {
        ui_draw(&state, image);
        break;
      }

      if (target_page == state.current_page) {
        ui_draw(&state, image);
        break;
      }

      EncodedImage* next_image = get_image_from_pdf(pdf, target_page, 144);
      if (next_image == NULL) {
        goto cleanup;
      }

      destroy_encoded_image(image);
      image = next_image;

      state.current_page = target_page;
      state.zoom = 1.0f;
      state.pan_x = 0.0f;
      state.pan_y = 0.0f;

      if (ui_draw(&state, image) != 0) {
        goto cleanup;
      }

      break;
    }
    case '+':
    case '=':
      if (!zoom_in(&state.zoom)) {
        break;
      }
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case '-':
      if (!zoom_out(&state.zoom)) {
        break;
      }
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case '0':
      state.zoom = 1.0f;
      state.pan_x = 0.0f;
      state.pan_y = 0.0f;
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'l':
    case KEY_RIGHT:
      if (state.current_page >= total_pages - 1) {
        break;
      }

      if (next_page(&image, pdf, &state.current_page, total_pages) != 0) {
        goto cleanup;
      }

      state.zoom = 1.0f;
      state.pan_x = 0.0f;
      state.pan_y = 0.0f;

      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'h':
    case KEY_LEFT:
      if (state.current_page == 0) {
        break;
      }

      if (previous_page(&image, pdf, &state.current_page) != 0) {
        goto cleanup;
      }

      state.zoom = 1.0f;
      state.pan_x = 0.0f;
      state.pan_y = 0.0f;

      if (ui_draw(&state, image) != 0) {
        goto cleanup;
      }

      flushinp();
      break;

    case 'H':
      if (state.zoom <= 1.0f || !pan_left(&state.pan_x)) {
        break;
      }
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'L':
      if (state.zoom <= 1.0f || !pan_right(&state.pan_x)) {
        break;
      }
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();

      break;
    case 'K':
      if (state.zoom <= 1.0f || !pan_up(&state.pan_y)) {
        break;
      }
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'J':
      if (state.zoom <= 1.0f || !pan_down(&state.pan_y)) {
        break;
      }
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case KEY_RESIZE:
      if (ui_update_layout(&state) != 0) {
        goto cleanup;
      }
      if (ui_draw(&state, image) != 0) {
        goto cleanup;
      }
      break;
    case 'q':
    case 'Q':
      state.running = false;
      break;
    }
  }

  status = EXIT_SUCCESS;

cleanup:
  terminal_clear_images();
  destroy_encoded_image(image);

  return status;
}

void ui_cleanup(void) { endwin(); }
