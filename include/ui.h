#ifndef UI_H
#define UI_H

#include "image.h"
#include <ncurses.h>
#include <stdint.h>

typedef struct UIState UIState;
typedef struct PDFLayout PDFLayout;

int32_t ui_init(void);
int32_t ui_run(const EncodedImage* image, int32_t current_page,
               int32_t total_pages);
void ui_cleanup(void);

#endif
