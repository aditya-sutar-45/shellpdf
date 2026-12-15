#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <terminal.h>

int32_t terminal_display_render(const char* bytes, size_t bytes_size,
                                int32_t width, int32_t height) {
  if (bytes == NULL) {
    return 1;
  }

  if (bytes_size == 0 || height <= 0 || width <= 0) {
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
      fprintf(stdout, "\033_Ga=T,f=24,s=%d,v=%d,m=%d;", (int)width, (int)height,
              more);
    } else {
      fprintf(stdout, "\033_Gm=%d;", more);
    }

    fwrite(bytes + offset, 1, chunk_size, stdout);
    fwrite("\033\\", 1, 2, stdout);

    offset += chunk_size;
  }

  return 0;
}
