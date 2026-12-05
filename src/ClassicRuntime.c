/* Classic Memory Manager boundary for the C routines used by the plug-in.
 * Adapted from REALBasic TLS's MIT-licensed runtime by George Böhnisch.
 */
#include <Memory.h>
#include <stdlib.h>
#include <string.h>

void *malloc(size_t size)
{
    if (size > 0x7fffffffu) return NULL;
    return NewPtr((Size)(size ? size : 1));
}

void free(void *block)
{
    if (block) DisposePtr((Ptr)block);
}

void *realloc(void *block, size_t size)
{
    void *replacement;
    size_t old_size;
    if (!block) return malloc(size);
    if (!size) {
        free(block);
        return NULL;
    }
    old_size = (size_t)GetPtrSize((Ptr)block);
    if (size <= old_size) return block;
    replacement = malloc(size);
    if (!replacement) return NULL;
    BlockMoveData(block, replacement, (Size)old_size);
    free(block);
    return replacement;
}

void *memcpy(void *destination, const void *source, size_t size)
{
    if (size) BlockMoveData(source, destination, (Size)size);
    return destination;
}

void *memmove(void *destination, const void *source, size_t size)
{
    if (size) BlockMoveData(source, destination, (Size)size);
    return destination;
}

void *memset(void *destination, int byte, size_t size)
{
    unsigned char *out = destination;
    size_t i;
    for (i = 0; i < size; ++i) out[i] = (unsigned char)byte;
    return destination;
}

int memcmp(const void *left, const void *right, size_t size)
{
    const unsigned char *a = left;
    const unsigned char *b = right;
    size_t i;
    for (i = 0; i < size; ++i) {
        if (a[i] != b[i]) return (int)a[i] - (int)b[i];
    }
    return 0;
}

size_t strlen(const char *text)
{
    const char *end = text;
    while (*end) ++end;
    return (size_t)(end - text);
}

char *strncpy(char *destination, const char *source, size_t size)
{
    size_t i;
    for (i = 0; i < size && source[i]; ++i) destination[i] = source[i];
    for (; i < size; ++i) destination[i] = 0;
    return destination;
}
