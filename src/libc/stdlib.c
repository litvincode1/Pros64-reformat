#include "include/stdlib.h"
#include "../kernel/mm/mem.h"

void* malloc(size_t size) {
    return kmalloc(size);
}

void* calloc(size_t n, size_t size) {
    return kcalloc(n, size);
}

void *realloc(void *p, size_t size) {
    return krealloc(p, size);
}

void free(const void *ptr) {
    kfree(ptr);
}