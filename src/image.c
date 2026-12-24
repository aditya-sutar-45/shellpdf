#include <base64.h>
#include <image.h>
#include <pdf.h>
#include <renderer.h>
#include <stdint.h>
#include <stdlib.h>

EncodedImage* get_image_from_pdf(PDFDocument* pdf, int32_t page_index,
                                 int32_t dpi) {
  if (pdf == NULL) {
    return NULL;
  }
  if (page_index < 0 || page_index >= get_page_count(pdf)) {
    return NULL;
  }
  if (dpi <= 0) {
    return NULL;
  }

  EncodedImage* image = NULL;
  PDFPage* page = NULL;
  RenderedPage* render = NULL;

  unsigned char* rgb_pixels = NULL;
  size_t rgb_size = 0;

  char* encoded = NULL;
  size_t encoded_output_size = 0;

  page = load_pdf_page(pdf, page_index);
  if (page == NULL) {
    goto cleanup;
  }

  render = create_page_render(page, dpi);
  if (render == NULL) {
    goto cleanup;
  }

  if (copy_render_to_rgb(render, &rgb_pixels, &rgb_size) != 0) {
    goto cleanup;
  }

  encoded = base64_encoder(rgb_pixels, rgb_size, &encoded_output_size);
  if (encoded == NULL) {
    goto cleanup;
  }

  image = malloc(sizeof(EncodedImage));
  if (image == NULL) {
    goto cleanup;
  }

  image->data = encoded;
  image->size = encoded_output_size;
  image->width = get_render_width(render);
  image->height = get_render_height(render);

  encoded = NULL;

cleanup:
  free(encoded);
  free(rgb_pixels);
  render_destroy(render);
  page_destroy(page);

  return image;
}

uint32_t generate_image_id() {
  uint32_t id;
  do {
    id = arc4random();
  } while (id == 0);

  return id;
}

void destroy_encoded_image(EncodedImage* image) {
  if (image == NULL) {
    return;
  }

  free(image->data);
  free(image);
}

void init_page_slots(PageSlot* buffer) {
  buffer[0].image = NULL;
  buffer[1].image = NULL;

  buffer[0].image_id = generate_image_id();
  do {
    buffer[1].image_id = generate_image_id();
  } while (buffer[1].image_id == buffer[0].image_id);
}
