#ifndef _STDLIB_H
#define _STDLIB_H

#include <stddef.h>

void* malloc(size_t size);
void* calloc(size_t, size_t size);
void* realloc(void *p, size_t size);
void free(const void *ptr);

#endif /* _STDLIB_H */