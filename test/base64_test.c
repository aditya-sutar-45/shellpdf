#include <base64.h>
#include <stdio.h>

int main() {
  const unsigned char test[] = "Man";
  size_t encoded_size = 0;

  char* encoded = base64_encoder(test, 3, &encoded_size);

  printf("%s\n", encoded);

  return 0;
}
