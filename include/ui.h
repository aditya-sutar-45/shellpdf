#ifndef UI_H
#define UI_H

#include "pdf.h"
#include <ncurses.h>
#include <stdint.h>

typedef struct UIState UIState;
typedef struct PDFLayout PDFLayout;

int32_t ui_init(void);
int32_t ui_run(PDFDocument* pdf, int32_t initial_page);
void ui_cleanup(void);

#endif
