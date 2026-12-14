#ifndef BASE64_H
#define BASE64_H

#include <stddef.h>
char* base64_encoder(const unsigned char* data, size_t input_size,
                     size_t* output_size);

#endif
