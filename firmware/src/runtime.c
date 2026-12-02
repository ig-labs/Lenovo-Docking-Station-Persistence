#include <stddef.h>

__attribute__((used, externally_visible))
void *memset(void *destination, int value, size_t length)
{
    unsigned char *out = destination;
    while (length--) *out++ = (unsigned char)value;
    return destination;
}

void *memcpy(void *destination, const void *source, size_t length)
{
    unsigned char *out = destination;
    const unsigned char *in = source;
    while (length--) *out++ = *in++;
    return destination;
}

void *memmove(void *destination, const void *source, size_t length)
{
    unsigned char *out = destination;
    const unsigned char *in = source;
    if (out < in) {
        while (length--) *out++ = *in++;
    } else if (out > in) {
        out += length;
        in += length;
        while (length--) *--out = *--in;
    }
    return destination;
}
