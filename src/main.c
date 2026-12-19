#include <base64.h>
#include <fpdfview.h>
#include <image.h>
#include <pdf.h>
#include <renderer.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <terminal.h>
#include <ui.h>
#include <unistd.h>

int main(int argc, char** argv) {
  int32_t status = EXIT_FAILURE;

  if (argc != 2) {
    fprintf(stderr, "Invalid arguments; usage: %s <file_path>\n", argv[0]);
    return status;
  }
  const char* file_path = argv[1];
  if (access(file_path, F_OK) != 0) {
    fprintf(stderr, "file path: '%s' does not exits\n", file_path);
    return status;
  }

  int32_t ui_active = 0;

  PDFDocument* pdf = NULL;
  pdf_init();

  pdf = create(file_path);
  if (pdf == NULL) {
    fprintf(stderr, "failed to create document\n");
    goto cleanup;
  }

  if (ui_init() != 0) {
    fprintf(stderr, "failed to initialize terminal\n");
    goto cleanup;
  }
  ui_active = 1;
  if (ui_run(pdf, 0) != 0) {
    fprintf(stderr, "failed to run the tui\n");
    goto cleanup;
  }

  status = EXIT_SUCCESS;

cleanup:
  if (ui_active) {
    ui_cleanup();
  }

  pdf_destroy(pdf);
  pdf_shutdown();

  return status;
}
