#include <image.h>
#include <ncurses.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <terminal.h>
#include <ui.h>
#include <unistd.h>

struct UIState {
  bool running;

  int32_t current_page;
  int32_t total_pages;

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

static void zoom_in(float* zoom) {
  *zoom *= 1.2f;
  if (*zoom > 4.0f) {
    *zoom = 4.0f;
  }
}

static void zoom_out(float* zoom) {
  *zoom /= 1.2f;
  if (*zoom < 0.25f) {
    *zoom = 0.25f;
  }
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

static int32_t ui_draw(const UIState* state, const EncodedImage* image) {
  terminal_clear_images();
  erase();

  mvprintw(0, 0, "shellpdf");
  mvprintw(0, state->terminal_cols - 15, "Page %d of %d",
           state->current_page + 1, state->total_pages);

  refresh();

  if (ui_draw_viewport(state) != 0) {
    return 1;
  }

  refresh();

  int32_t available_cols = state->pdf_viewport_cols - 2;
  int32_t available_rows = state->pdf_viewport_rows - 2;
  int32_t cell_width;
  int32_t cell_height;

  if (terminal_get_cell_pixel_size(&cell_width, &cell_height) != 0) {
    return 1;
  }

  double viewport_aspect = ((double)available_cols * cell_width) /
                           ((double)available_rows * cell_height);

  int32_t src_x = 0;
  int32_t src_y = 0;
  int32_t src_width = image->width;
  int32_t src_height = image->height;

  int32_t dest_cols = available_cols;
  int32_t dest_rows = available_rows;

  if (state->zoom > 1.0f) {
    src_height = (int32_t)(image->height / state->zoom);
    if (src_height < 1) {
      src_height = 1;
    }
    src_width = (int32_t)(src_height * viewport_aspect);
    if (src_width > image->width) {
      src_width = image->width;
    }
    if (src_width < 1) {
      src_width = 1;
    }

    src_x = (image->width - src_width) / 2;
    src_y = (image->height - src_height) / 2;

    dest_rows = available_rows;
  } else if (state->zoom < 1.0f) {
    dest_rows = (int32_t)(available_rows * state->zoom);

    if (dest_rows < 1)
      dest_rows = 1;
  }

  int32_t source_cols;
  int32_t source_rows;

  if (terminal_pixels_to_cells(src_width, src_height, &source_cols,
                               &source_rows) != 0) {
    return 1;
  }

  dest_cols = (int32_t)(((int64_t)source_cols * dest_rows + source_rows - 1) /
                        source_rows);

  int32_t x = state->pdf_viewport_x + 1 + (available_cols - dest_cols) / 2;

  int32_t y = state->pdf_viewport_y + 1 + (available_rows - dest_rows) / 2;

  move(y, x);
  refresh();

  if (terminal_display_render(image, src_x, src_y, src_width, src_height,
                              dest_rows) != 0) {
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

int32_t ui_run(const EncodedImage* image, int32_t current_page,
               int32_t total_pages) {
  if (image == NULL || total_pages <= 0 || current_page < 0 ||
      current_page >= total_pages) {
    return 1;
  }

  erase();
  move(0, 0);
  refresh();

  UIState state = {
      .running = true,
      .current_page = current_page,
      .total_pages = total_pages,

      .zoom = 1.0f,
  };

  getmaxyx(stdscr, state.terminal_rows, state.terminal_cols);

  if (state.terminal_cols < 5 || state.terminal_rows < 6) {
    return 1;
  }

  state.pdf_viewport_x = 1;
  state.pdf_viewport_y = 2;
  state.pdf_viewport_cols = state.terminal_cols - 2;
  state.pdf_viewport_rows = state.terminal_rows - 3;

  if (ui_draw(&state, image) != 0) {
    fprintf(stderr, "failed to draw\n");
    return 1;
  }

  while (state.running) {
    int32_t ch = getch();

    switch (ch) {
    case '+':
    case '=':
      zoom_in(&state.zoom);
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        return 1;
      }
      break;
    case '-':
      zoom_out(&state.zoom);
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        return 1;
      }
      break;
    case '0':
      state.zoom = 1.0f;
      if (ui_draw(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        return 1;
      }
      break;
    case KEY_RESIZE:
      getmaxyx(stdscr, state.terminal_rows, state.terminal_cols);

      if (state.terminal_cols < 5 || state.terminal_rows < 6) {
        return 1;
      }

      state.pdf_viewport_x = 1;
      state.pdf_viewport_y = 2;
      state.pdf_viewport_cols = state.terminal_cols - 2;
      state.pdf_viewport_rows = state.terminal_rows - 3;
      if (ui_draw(&state, image) != 0) {
        return 1;
      }
      break;
    case 'q':
    case 'Q':
      state.running = false;
      break;
    }
  }

  return 0;
}

void ui_cleanup(void) { endwin(); }
