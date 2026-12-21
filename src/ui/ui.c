#include <image.h>
#include <ncurses.h>
#include <pdf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <terminal.h>
#include <ui.h>
#include <unistd.h>

#include "ui_internal.h"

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
  if (terminal_transmit_image(image, UI_IMAGE_ID) != 0) {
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
        ui_update_view(&state, image);
        break;
      }

      if (target_page == state.current_page) {
        ui_update_view(&state, image);
        break;
      }

      EncodedImage* next_image = get_image_from_pdf(pdf, target_page, 144);
      if (next_image == NULL) {
        goto cleanup;
      }

      if (terminal_delete_image(UI_IMAGE_ID) != 0) {
        destroy_encoded_image(next_image);
        goto cleanup;
      }

      destroy_encoded_image(image);
      image = next_image;

      if (terminal_transmit_image(image, UI_IMAGE_ID) != 0) {
        goto cleanup;
      }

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
      if (ui_update_view(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case '-':
      if (!zoom_out(&state.zoom)) {
        break;
      }
      if (ui_update_view(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case '0':
      state.zoom = 1.0f;
      state.pan_x = 0.0f;
      state.pan_y = 0.0f;
      if (ui_update_view(&state, image) != 0) {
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

      if (terminal_delete_image(UI_IMAGE_ID) != 0) {
        goto cleanup;
      }
      if (next_page(&image, pdf, &state.current_page, total_pages) != 0) {
        goto cleanup;
      }
      if (terminal_transmit_image(image, UI_IMAGE_ID) != 0) {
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

      if (terminal_delete_image(UI_IMAGE_ID) != 0) {
        goto cleanup;
      }
      if (previous_page(&image, pdf, &state.current_page) != 0) {
        goto cleanup;
      }
      if (terminal_transmit_image(image, UI_IMAGE_ID) != 0) {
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
      if (ui_update_view(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'L':
      if (state.zoom <= 1.0f || !pan_right(&state.pan_x)) {
        break;
      }
      if (ui_update_view(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();

      break;
    case 'K':
      if (state.zoom <= 1.0f || !pan_up(&state.pan_y)) {
        break;
      }
      if (ui_update_view(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'J':
      if (state.zoom <= 1.0f || !pan_down(&state.pan_y)) {
        break;
      }
      if (ui_update_view(&state, image) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case KEY_RESIZE:
      if (ui_update_layout(&state) != 0) {
        goto cleanup;
      }
      if (ui_update_view(&state, image) != 0) {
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
  terminal_delete_image(UI_IMAGE_ID);
  destroy_encoded_image(image);

  return status;
}

void ui_cleanup(void) { endwin(); }
