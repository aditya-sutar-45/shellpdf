#include "image.h"
#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <terminal.h>
#include <unistd.h>

int32_t terminal_transmit_image(const EncodedImage* image, uint32_t image_id) {
  if (image == NULL || image_id == 0) {
    return 1;
  }

  if (image->data == NULL || image->size == 0 || image->width <= 0 ||
      image->height <= 0) {
    fprintf(stderr, "invalid image arguments\n");
    return 1;
  }

  if (image->size % 4 != 0) {
    fprintf(stderr, "invalid Base64 encoding size\n");
    return 1;
  }

  for (size_t offset = 0; offset < image->size;) {
    size_t remaining = image->size - offset;

    size_t chunk_size =
        remaining < KITTY_CHUNK_SIZE ? remaining : KITTY_CHUNK_SIZE;

    int32_t first_chunk = (offset == 0);
    int32_t final_chunk = (chunk_size == remaining);

    int32_t more = final_chunk ? 0 : 1;

    if (first_chunk) {
      if (fprintf(stdout, "\033_Ga=t,f=24,s=%d,v=%d,i=%" PRIu32 ",m=%d,q=1;",
                  (int)image->width, (int)image->height, image_id, more) < 0) {
        fprintf(stderr, "failed to write Kitty control data\n");
        return 1;
      }
    } else {
      if (fprintf(stdout, "\033_Gm=%d;", more) < 0) {
        fprintf(stderr, "failed to write Kitty control data\n");
        return 1;
      }
    }

    if (fwrite(image->data + offset, 1, chunk_size, stdout) != chunk_size) {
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

int32_t terminal_place_image(uint32_t image_id, uint32_t placement_id,
                             int32_t src_x, int32_t src_y, int32_t src_width,
                             int32_t src_height, int32_t dest_cols,
                             int32_t dest_rows) {
  if (image_id == 0 || placement_id == 0) {
    return 1;
  }

  if (src_x < 0 || src_y < 0 || src_width <= 0 || src_height <= 0 ||
      dest_cols <= 0 || dest_rows <= 0) {
    return 1;
  }

  if (fprintf(stdout,
              "\033_Ga=p,i=%" PRIu32 ",p=%" PRIu32
              ",x=%d,y=%d,w=%d,h=%d,c=%d,r=%d,C=1,q=1;\033\\",
              image_id, placement_id, src_x, src_y, src_width, src_height,
              dest_cols, dest_rows) < 0) {
    fprintf(stderr, "failed to write Kitty placement data\n");
    return 1;
  }

  if (fflush(stdout) == EOF) {
    perror("failed to flush stdout");
    return 1;
  }

  return 0;
}

int32_t terminal_delete_image(uint32_t image_id) {
  if (image_id == 0) {
    return 1;
  }

  if (fprintf(stdout, "\033_Ga=d,d=I,i=%" PRIu32 ",q=1;\033\\", image_id) < 0) {
    fprintf(stderr, "failed to write Kitty deletion command\n");
    return 1;
  }

  if (fflush(stdout) == EOF) {
    perror("failed to flush stdout");
    return 1;
  }

  return 0;
}

int32_t terminal_pixels_to_cells(int32_t pixel_width, int32_t pixel_height,
                                 int32_t* cols, int32_t* rows) {
  if (pixel_width <= 0 || pixel_height <= 0 || cols == NULL || rows == NULL) {
    return 1;
  }

  struct winsize ws = {0};

  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1) {
    return 1;
  }

  if (ws.ws_col == 0 || ws.ws_row == 0 || ws.ws_xpixel == 0 ||
      ws.ws_ypixel == 0) {
    return 1;
  }

  int32_t cell_width = ws.ws_xpixel / ws.ws_col;
  int32_t cell_height = ws.ws_ypixel / ws.ws_row;

  if (cell_width == 0 || cell_height == 0) {
    return 1;
  }

  // Ceiling division
  *cols = pixel_width / cell_width + (pixel_width % cell_width != 0);
  *rows = pixel_height / cell_height + (pixel_height % cell_height != 0);

  return 0;
}

int32_t terminal_get_cell_pixel_size(int32_t* width, int32_t* height) {
  if (width == NULL || height == NULL) {
    return 1;
  }

  struct winsize ws = {0};

  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1) {
    return 1;
  }

  if (ws.ws_col == 0 || ws.ws_row == 0 || ws.ws_xpixel == 0 ||
      ws.ws_ypixel == 0) {
    return 1;
  }

  *width = ws.ws_xpixel / ws.ws_col;
  *height = ws.ws_ypixel / ws.ws_row;

  if (*width == 0 || *height == 0) {
    return 1;
  }

  return 0;
}
