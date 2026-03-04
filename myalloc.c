#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "myalloc.h"
#include "mycommon.h"


#define HEADER_FOOTER_SIZE 8
#define MIN_BLOCK_SIZE 16

/*----------HELPER------------*/
size_t block_size(uint64_t header){
    return (size_t)(header & ~0x7ULL); //clear lower 3 bits and keep only size bits
}

bool block_is_allocated(uint64_t header){
    return (header & 0x1ULL) != 0; //clear all bits besides lowest bit (allocated bit)
}

uint64_t create_header(uint64_t size, uint64_t allocated){ //created the header of a block
    return (uint64_t)(size | (allocated ? 0x1 : 0x0));
}

void write_block(char* block_start, size_t size, bool allocated){
    uint64_t header_value = create_header(size, allocated);
    *(uint64_t*)(block_start) = header_value;
    *(uint64_t*)(block_start + size - HEADER_FOOTER_SIZE) = header_value;
}

/*------------INITIALIZE HEAP----------------*/

void *my_init(void *heap_start, void *heap_end){ //pointers to starts and end of heap
    if(heap_start == NULL || heap_end == NULL) return NULL;

    heap_info_t* heap_info = (heap_info_t*)(heap_start);
    heap_info->heap_start = heap_start;
    heap_info->heap_end = heap_end; //stores values in heap. Will survive past life of function #init

    char* first_block = (char*)(((uintptr_t)heap_start + sizeof(heap_info_t) + 7) & ~0x7ULL); //rounds up to multiple of 8
    size_t free_size = (size_t)(((char*)heap_end - first_block) & ~0x7ULL);

    if(free_size >= MIN_BLOCK_SIZE) write_block(first_block, free_size, false);
    
    return heap_info;
}

void *my_alloc(void *heap_handle, size_t nbytes){
    if(nbytes == 0) return NULL;

    heap_info_t* heap_info = (heap_info_t*)heap_handle;

    size_t requested_size = (nbytes+ 2*HEADER_FOOTER_SIZE + 7) & ~0x7ULL;
    if(requested_size < MIN_BLOCK_SIZE) requested_size = MIN_BLOCK_SIZE;

    char* current_block = (char*)(((uintptr_t)heap_info->heap_start + sizeof(heap_info_t) + 7) & ~0x7ULL);

    while(current_block + HEADER_FOOTER_SIZE <= (char*)heap_info->heap_end){
        size_t current_size = (size_t)block_size(*(uint64_t*)current_block);

        if(current_size < MIN_BLOCK_SIZE) break;

        if(!block_is_allocated(*(uint64_t*)current_block) && current_size >= requested_size){ //if free block is large enough, allocate in some way
            if(current_size >= requested_size + MIN_BLOCK_SIZE){
                write_block(current_block + requested_size, current_size - requested_size, false); //split free block using space paste requested size
                write_block(current_block, requested_size, true); //allocated block = requested_size
            }
            else{ //allocate entire block
                write_block(current_block, current_size, true);
            }
            return current_block + HEADER_FOOTER_SIZE; //return first usable space
        }
        current_block += current_size;
    }
    return NULL;

}

void my_free(void *heap_handle, void *p){
    if(p == NULL) return;

    heap_info_t* heap_info = (heap_info_t*)heap_handle;
    char* block_start = (char*)p - HEADER_FOOTER_SIZE;
    size_t sizeof_block = block_size(*(uint64_t*)block_start);

    write_block(block_start, sizeof_block, false); //now block is free

    /*---------forward coallesce---------*/
    char* next_block = block_start + sizeof_block;
    if(next_block < (char*)heap_info->heap_end && !block_is_allocated(*(uint64_t*)next_block)){ //if block is in heap and free
        sizeof_block += block_size(*(uint64_t*)next_block);
    }
    /*----------backward coallesce---------*/

    char* first_block = (char*)(((uintptr_t)heap_info->heap_start + sizeof(heap_info_t) + 7) & ~0x7ULL);
    if(block_start > first_block){
        char* prev_footer = block_start - HEADER_FOOTER_SIZE;
        if(!block_is_allocated(*(uint64_t*)prev_footer)){
            size_t prev_size = block_size(*(uint64_t*)prev_footer);
            sizeof_block += prev_size;
            block_start -= prev_size;
        }
    }
    write_block(block_start, sizeof_block, false);
    //coallesce

}

void *my_realloc(void *heap_handle, void *prev, size_t nbytes){
    if(prev == NULL) return my_alloc(heap_handle, nbytes); //allocated new space if prev pointer DNE

    if(nbytes == 0) { //size = 0 means deallocate block -> free
        my_free(heap_handle, prev);
        return NULL;
    }

    heap_info_t* heap_info = (heap_info_t*)heap_handle;
    char* old_block_start = (char*)prev - HEADER_FOOTER_SIZE;
    size_t old_size = block_size(*(uint64_t*)old_block_start);
    size_t requested_size = (nbytes + 2*HEADER_FOOTER_SIZE + 7) & ~0x7ULL;

    if(requested_size == old_size) return prev; //if sizes are equal there is nothing to do
    if(requested_size < MIN_BLOCK_SIZE) requested_size = MIN_BLOCK_SIZE;
/*------------shrink--------------*/
    if(requested_size + MIN_BLOCK_SIZE <= old_size){ //can only shrink if there is at least space for a minimum sized block
        write_block(old_block_start, requested_size, true); //make new block shrunken
        write_block(old_block_start + requested_size, old_size - requested_size, false);
        my_free(heap_handle, old_block_start + requested_size + HEADER_FOOTER_SIZE); //give first free space of free block we just wrote
        return prev;
    }

/*------------expand------------*/
    char* next_block_start = old_block_start + old_size;
    size_t next_size = (next_block_start < (char*)heap_info->heap_end && !block_is_allocated(*(uint64_t*)next_block_start))
        ? block_size(*(uint64_t*)next_block_start) : 0; //make sure next block is in heap
    
    char* first_block_start = (char*)(((uintptr_t)heap_info->heap_start + sizeof(heap_info_t) + 7) & ~0x7ULL);
    char* prev_footer = old_block_start - HEADER_FOOTER_SIZE;
    size_t prev_size = (old_block_start > first_block_start && !block_is_allocated(*(uint64_t*)(prev_footer)))
        ? block_size(*(uint64_t*)(prev_footer) ) : 0;

    
    if(old_size + prev_size + next_size >= requested_size){

        char* new_block_start = (old_size + next_size >= requested_size)
            ? old_block_start : old_block_start - prev_size;
        if(new_block_start != old_block_start) //if header location changed, must cpy data over to new start
            memmove(new_block_start + HEADER_FOOTER_SIZE, old_block_start + HEADER_FOOTER_SIZE, old_size - 2*HEADER_FOOTER_SIZE);

        size_t total_size = (new_block_start == old_block_start)
            ? old_size + next_size : old_size + next_size + prev_size;
        
            if(total_size >= requested_size + MIN_BLOCK_SIZE){ //if space for new block, split block
                write_block(new_block_start, requested_size, true);
                write_block(new_block_start + requested_size, total_size - requested_size, false);
                my_free(heap_handle, new_block_start + requested_size + HEADER_FOOTER_SIZE);
            }else { //equal to requested size
                write_block(new_block_start, total_size, true);
            }
            return new_block_start + HEADER_FOOTER_SIZE; //return first usable space
    }
    //if all fails, just allocated a new block of space. copy data into that new block and free old block
    void* new_space = my_alloc(heap_handle, nbytes);
    if(new_space == NULL) return NULL;

    memcpy((char*)new_space, old_block_start + HEADER_FOOTER_SIZE, old_size - 2*HEADER_FOOTER_SIZE);
    my_free(heap_handle, old_block_start + HEADER_FOOTER_SIZE);

    return new_space;

}

