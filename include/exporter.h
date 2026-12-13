#ifndef EXPORTER_H
#define EXPORTER_H

#include <renderer.h>
#include <stdint.h>

int32_t export_PPM(const RenderedPage* render, const char* output_path);

#endif
