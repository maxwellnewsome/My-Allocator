#ifndef MYALLOC_H
#define MYALLOC_H

#include <stdlib.h>
#include <stdbool.h>

void *my_init(void *heap_start, void *heap_end);

void *my_alloc(void *heap_handle, size_t nbytes);

void my_free(void *heap_handle, void *p);


void *my_realloc(void *heap_handle, void *prev, size_t nbytes);


int my_debug(void *heap_handle, int op);

/*------------HELPERS------------*/
size_t block_size(uint64_t header);
bool block_is_allocated(uint64_t header);
uint64_t create_header(uint64_t size, uint64_t allocated);
void write_block(char* block_start, size_t size, bool allocated);

#endif 
