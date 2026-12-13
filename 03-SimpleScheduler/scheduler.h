#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#define JOB_PATH_SIZE 4096

typedef struct {
    char path[JOB_PATH_SIZE];
} JobRequest;

static inline int parse_int(const char *text, int minimum, int *out) {
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno || end == text || *end || value < minimum || value > INT_MAX)
        return -1;
    *out = (int)value;
    return 0;
}

#endif
