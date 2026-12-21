#ifndef TERMINAL_H
#define TERMINAL_H

#include "image.h"
#include <stddef.h>
#include <stdint.h>

#define KITTY_CHUNK_SIZE 4096

int32_t terminal_transmit_image(const EncodedImage* image, uint32_t image_id);
// src = pixel region of the original PDF image
// dest = terminal cell dimensions
int32_t terminal_place_image(uint32_t image_id, uint32_t placement_id,
                             int32_t src_x, int32_t src_y, int32_t src_width,
                             int32_t src_height, int32_t dest_cols,
                             int32_t dest_rows);

int32_t terminal_pixels_to_cells(int32_t pixel_width, int32_t pixel_height,
                                 int32_t* cols, int32_t* rows);

int32_t terminal_get_cell_pixel_size(int32_t* width, int32_t* height);

int32_t terminal_delete_image(uint32_t image_id);

#endif
