#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <terminal.h>

int32_t terminal_init(void) {
  if (printf("\x1b[?1049h") < 0) {
    return 1;
  }

  if (printf("\033[2J\033[H\033[?25l") < 0 || fflush(stdout) == EOF) {
    // terminal restoration.
    printf("\033[?25h\x1b[?1049l");
    fflush(stdout);
    return 1;
  }

  return 0;
}

int32_t terminal_display_render(const char* bytes, size_t bytes_size,
                                int32_t width, int32_t height) {
  if (bytes == NULL || bytes_size == 0 || width <= 0 || height <= 0) {
    fprintf(stderr, "invalid image arguments\n");
    return 1;
  }

  if (bytes_size % 4 != 0) {
    fprintf(stderr, "invalid Base64 encoding size\n");
    return 1;
  }

  for (size_t offset = 0; offset < bytes_size;) {
    size_t remaining = bytes_size - offset;

    size_t chunk_size =
        remaining < KITTY_CHUNK_SIZE ? remaining : KITTY_CHUNK_SIZE;

    int32_t first_chunk = (offset == 0);
    int32_t final_chunk = (chunk_size == remaining);

    int32_t more = final_chunk ? 0 : 1;

    if (first_chunk) {
      if (fprintf(stdout, "\033_Ga=T,f=24,s=%d,v=%d,m=%d;", (int)width,
                  (int)height, more) < 0) {
        fprintf(stderr, "failed to write Kitty control data\n");
        return 1;
      }
    } else {
      if (fprintf(stdout, "\033_Gm=%d;", more) < 0) {
        fprintf(stderr, "failed to write Kitty control data\n");
        return 1;
      }
    }

    if (fwrite(bytes + offset, 1, chunk_size, stdout) != chunk_size) {
      fprintf(stderr, "failed to write Kitty payload\n");
      return 1;
    }

    if (fwrite("\033\\", 1, 2, stdout) != 2) {
      fprintf(stderr, "failed to write Kitty terminator\n");
      return 1;
    }

    offset += chunk_size;
  }

  if (fflush(stdout) == EOF) {
    perror("failed to flush stdout");
    return 1;
  }

  return 0;
}

int32_t terminal_cleanup(void) {
  if (printf("\033[?25h") < 0) {
    return 1;
  }

  if (printf("\x1b[?1049l") < 0 || fflush(stdout) == EOF) {
    return 1;
  }

  return 0;
}
