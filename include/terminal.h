#ifndef TERMINAL_H
#define TERMINAL_H

#include <stddef.h>
#include <stdint.h>

#define KITTY_CHUNK_SIZE 4096

int32_t terminal_init(void);
int32_t terminal_display_render(const char* bytes, size_t bytes_size,
                                int32_t width, int32_t height);
int32_t terminal_cleanup(void);

#endif
