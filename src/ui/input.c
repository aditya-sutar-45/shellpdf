#include "ui_internal.h"
#include <errno.h>
#include <stdlib.h>

int32_t ui_read_page_input(const UIState* state, int32_t* input_page_index) {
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
