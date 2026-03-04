#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "myalloc.h"
#include "mycommon.h"

#define HEAP_SIZE 4096
#define MAX_PTRS 100

void heapDump(void* heapHandle, FILE* outFile){
    if(heapHandle == NULL) return;

    heap_info_t* heap_info = (heap_info_t*)heapHandle;
    
    char* block = (char*)(((uintptr_t)heap_info->heap_start + sizeof(heap_info_t) + 7) & ~0x7ULL);

    while(block < (char*)heap_info->heap_end){
        uint64_t* block_start = (uint64_t*)block;
        size_t size = block_size(*block_start);
        bool isAllocated = block_is_allocated(*block_start);

        //start of block   |  size  | allocated?
        fprintf(outFile, "%ld %ld %d\n", (char*)block_start - (char*)heap_info->heap_start, size, isAllocated);

        block += size;
    }
    fprintf(outFile, "\n");
}


int main(){

    char heap[HEAP_SIZE];
    
    FILE* instructions = fopen("instructions.txt","r");
    if(instructions == NULL){
        printf("Failed to open instructions file\n");
        return 1;
    }

    FILE* trace = fopen("heap_trace.txt", "w");
    if(trace == NULL){
        printf("Failed to open trace file\n");
        return 1;
    }

    void* heap_handle = my_init(heap, heap + HEAP_SIZE);
    heapDump(heap_handle, trace); //get initial heap values

    void* ptrs[MAX_PTRS] = {0};
    int ptrCount = 0;
    int arg1, arg2;
    char function_name[20]; //character array to hold name of function to be executed

    while(fscanf(instructions, "%s", function_name) != EOF){

        if(strcmp(function_name, "alloc") ==  0){
            if(ptrCount < MAX_PTRS){
                fscanf(instructions, "%d", &arg1);
                ptrs[ptrCount] = my_alloc(heap_handle, arg1);
                ptrCount++;
            }
        }
        else if(strcmp(function_name, "free") == 0){
            fscanf(instructions, "%d", &arg1);
            if(arg1 >= 0 && arg1 < MAX_PTRS && ptrs[arg1] != NULL);
                my_free(heap_handle, ptrs[arg1]);
        }
        else if(strcmp(function_name, "realloc") == 0){
            fscanf(instructions, "%d %d", &arg1, &arg2);
            if(arg1 >= 0 && arg1 < MAX_PTRS && ptrs[arg1] != NULL);
                ptrs[arg1] = my_realloc(heap_handle, ptrs[arg1], arg2);
        }
        heapDump(heap_handle, trace);
    }
    fclose(instructions);
    fclose(trace);
    printf("Simulation complete");

    return 0;

}