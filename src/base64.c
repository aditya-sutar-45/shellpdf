#include <base64.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static const char base64_map[64] = {
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M',
    'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
    'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm',
    'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '+', '/'};

char* base64_encoder(const unsigned char* data, size_t input_size,
                     size_t* output_size) {
  if (data == NULL && input_size != 0) {
    fprintf(stderr, "invalid data or input_size");
    return NULL;
  }

  if (output_size == NULL) {
    fprintf(stderr, "output_size is NULL");
    return NULL;
  }
  *output_size = 0;

  size_t groups = input_size / 3;
  if (input_size % 3 != 0) {
    groups++;
  }

  if (groups > (SIZE_MAX - 1) / 4) {
    return NULL;
  }

  size_t encoded_size = groups * 4;

  char* encoded = malloc(encoded_size + 1);
  if (encoded == NULL) {
    return NULL;
  }

  unsigned char buffer[3];
  size_t c = 0;
  size_t cnt = 0;
  for (size_t i = 0; i < input_size; i++) {
    buffer[cnt++] = data[i];
    if (cnt == 3) {
      encoded[c++] = base64_map[buffer[0] >> 2];
      encoded[c++] = base64_map[((buffer[0] & 0x03) << 4) + (buffer[1] >> 4)];
      encoded[c++] = base64_map[((buffer[1] & 0x0f) << 2) + (buffer[2] >> 6)];
      encoded[c++] = base64_map[buffer[2] & 0x3f];
      cnt = 0;
    }
  }

  if (cnt > 0) {
    encoded[c++] = base64_map[buffer[0] >> 2];
    if (cnt == 1) {
      encoded[c++] = base64_map[(buffer[0] & 0x03) << 4];
      encoded[c++] = '=';
    } else { // if cnt == 2
      encoded[c++] = base64_map[((buffer[0] & 0x03) << 4) + (buffer[1] >> 4)];
      encoded[c++] = base64_map[(buffer[1] & 0x0f) << 2];
    }
    encoded[c++] = '=';
  }

  encoded[c] = '\0';
  *output_size = c;
  return encoded;
}
