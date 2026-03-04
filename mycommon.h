#ifndef MYCOMMON_H
#define MYCOMMON_H

#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    void* heap_start;
    void* heap_end;
} heap_info_t;

#endif 