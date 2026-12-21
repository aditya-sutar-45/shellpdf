#include <assert.h>
#include <base64.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
  const unsigned char test[] = "Man";
  size_t encoded_size = 0;

  char* encoded = base64_encoder(test, 3, &encoded_size);

  assert(encoded != NULL);
  assert(encoded_size == 4);
  assert(strcmp(encoded, "TWFu") == 0);

  printf("base64 encoding test passed\n");

  free(encoded);
  return 0;
}
