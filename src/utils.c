#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "minish.h"

void *xmalloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

void *xrealloc(void *ptr, size_t size) {
    void *new_ptr = realloc(ptr, size);
    if (new_ptr == NULL) {
        perror("realloc");
        exit(EXIT_FAILURE);
    }
    return new_ptr;
}

char *xstrdup(const char *s) {
    char *copy = strdup(s);
    if (copy == NULL) {
        perror("strdup");
        exit(EXIT_FAILURE);
    }
    return copy;
}
