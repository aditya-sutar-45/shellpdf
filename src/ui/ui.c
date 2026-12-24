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

static int32_t switch_to_page(PDFDocument* pdf, UIState* state, PageSlot* slots,
                              int16_t* front, int16_t* back,
                              int32_t page_index) {
  if (pdf == NULL || state == NULL || slots == NULL || front == NULL ||
      back == NULL) {
    return 1;
  }

  if (*front < 0 || *front > 1 || *back < 0 || *back > 1 || *front == *back) {
    return 1;
  }

  if (slots[*front].image == NULL || slots[*back].image != NULL ||
      page_index < 0 || page_index >= state->total_pages) {
    return 1;
  }

  slots[*back].image = get_image_from_pdf(pdf, page_index, 144);
  if (slots[*back].image == NULL) {
    return 1;
  }

  if (terminal_transmit_image(slots[*back].image, slots[*back].image_id) != 0) {
    return 1;
  }

  state->current_page = page_index;
  state->zoom = 1.0f;
  state->pan_x = 0.0f;
  state->pan_y = 0.0f;

  if (ui_update_view(state, &slots[*back]) != 0) {
    return 1;
  }

  if (terminal_delete_image(slots[*front].image_id) != 0) {
    return 1;
  }

  destroy_encoded_image(slots[*front].image);
  slots[*front].image = NULL;

  int16_t temp = *front;
  *front = *back;
  *back = temp;

  return 0;
}

static int32_t cleanup_page_slots(PageSlot* slots) {
  if (slots == NULL) {
    return 1;
  }

  int32_t status = 0;
  for (size_t i = 0; i < 2; i++) {
    if (slots[i].image == NULL) {
      continue;
    }

    if (terminal_delete_image(slots[i].image_id) != 0) {
      status = 1;
    }

    destroy_encoded_image(slots[i].image);
    slots[i].image = NULL;
  }

  return status;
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

  PageSlot slots[2] = {0};

  init_page_slots(slots);
  int16_t front = 0;
  int16_t back = 1;

  int32_t total_pages = get_page_count(pdf);
  if (initial_page < 0 || initial_page >= total_pages) {
    return 1;
  }

  erase();
  move(0, 0);
  refresh();

  int32_t status = EXIT_FAILURE;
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

  slots[front].image = get_image_from_pdf(pdf, initial_page, 144);
  if (slots[front].image == NULL) {
    goto cleanup;
  }
  if (terminal_transmit_image(slots[front].image, slots[front].image_id) != 0) {
    goto cleanup;
  }

  if (ui_draw(&state, &slots[front]) != 0) {
    fprintf(stderr, "failed to draw\n");
    goto cleanup;
  }

  while (state.running) {
    int32_t ch = getch();

    switch (ch) {
    case 'p': {
      int32_t target_page;
      if (ui_read_page_input(&state, &target_page) != 0) {
        ui_update_view(&state, &slots[front]);
        break;
      }

      if (target_page == state.current_page) {
        ui_update_view(&state, &slots[front]);
        break;
      }

      if (switch_to_page(pdf, &state, slots, &front, &back, target_page) != 0) {
        goto cleanup;
      }

      break;
    }
    case '+':
    case '=':
      if (!zoom_in(&state.zoom)) {
        break;
      }
      if (ui_update_view(&state, &slots[front]) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case '-':
      if (!zoom_out(&state.zoom)) {
        break;
      }
      if (ui_update_view(&state, &slots[front]) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case '0':
      state.zoom = 1.0f;
      state.pan_x = 0.0f;
      state.pan_y = 0.0f;
      if (ui_update_view(&state, &slots[front]) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'l':
    case KEY_RIGHT: {
      if (state.current_page >= total_pages - 1) {
        break;
      }

      int32_t target_page = state.current_page + 1;
      if (switch_to_page(pdf, &state, slots, &front, &back, target_page) != 0) {
        goto cleanup;
      }

      flushinp();
      break;
    }
    case 'h':
    case KEY_LEFT: {
      if (state.current_page == 0) {
        break;
      }

      int32_t target_page = state.current_page - 1;
      if (switch_to_page(pdf, &state, slots, &front, &back, target_page) != 0) {
        goto cleanup;
      }

      flushinp();
      break;
    }
    case 'H':
      if (state.zoom <= 1.0f || !pan_left(&state.pan_x)) {
        break;
      }
      if (ui_update_view(&state, &slots[front]) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'L':
      if (state.zoom <= 1.0f || !pan_right(&state.pan_x)) {
        break;
      }
      if (ui_update_view(&state, &slots[front]) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();

      break;
    case 'K':
      if (state.zoom <= 1.0f || !pan_up(&state.pan_y)) {
        break;
      }
      if (ui_update_view(&state, &slots[front]) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case 'J':
      if (state.zoom <= 1.0f || !pan_down(&state.pan_y)) {
        break;
      }
      if (ui_update_view(&state, &slots[front]) != 0) {
        fprintf(stderr, "failed to draw\n");
        goto cleanup;
      }
      flushinp();
      break;
    case KEY_RESIZE:
      if (ui_update_layout(&state) != 0) {
        goto cleanup;
      }
      if (ui_update_view(&state, &slots[front]) != 0) {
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
  if (cleanup_page_slots(slots) != 0) {
    status = EXIT_FAILURE;
  }

  return status;
}

void ui_cleanup(void) { endwin(); }
