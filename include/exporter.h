#ifndef EXPORTER_H
#define EXPORTER_H

#include <renderer.h>
#include <stdint.h>

int32_t export_PPM(const unsigned char* rgb_pixels, size_t rgb_size,
                   int32_t width, int32_t height, const char* output_path);

#endif
