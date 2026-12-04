# My-Allocator

A heap allocator in C (`malloc`, `free` and `realloc` written from scratch), plus a Python tool
that animates the heap block by block as a sequence of allocations runs.

## Allocator design (`myalloc.c`)

- **Implicit free list with boundary tags.** Every block starts with an 8-byte header and ends
  with an 8-byte footer, and both hold the same word. Block sizes are multiples of 8, so the low
  3 bits are free to use as flags, and bit 0 marks the block as allocated.
- **First-fit placement.** `my_alloc` walks the blocks from the start of the heap and takes the
  first free block that is big enough. If the leftover space can hold a minimum-size block
  (16 bytes), the block is split.
- **Immediate coalescing.** `my_free` merges the freed block with a free neighbour on either
  side. It finds the previous block through that block's footer, so the merge takes O(1).
- **In-place `realloc`.** `my_realloc` shrinks in place and frees the tail. To grow, it first
  tries to absorb the free block after it, then the one before it (moving the data with
  `memmove`). Only if neither has room does it fall back to allocate, copy and free.
- The heap's start and end are stored at the beginning of the heap region itself, so the
  allocator needs no global state.

```c
void *my_init(void *heap_start, void *heap_end);           // returns a heap handle
void *my_alloc(void *heap, size_t nbytes);
void  my_free(void *heap, void *p);
void *my_realloc(void *heap, void *prev, size_t nbytes);
```

## Heap visualizer

1. `driver.c` creates a 4 KB heap and runs the commands in `instructions.txt`:

   ```
   alloc 40          # ptr[n] = my_alloc(40)
   free 1            # my_free(ptr[1])
   realloc 2 120     # ptr[2] = my_realloc(ptr[2], 120)
   ```

   After every command it dumps each block's `offset size allocated` to `heap_trace.txt`.
2. `heap_animator.py` reads the trace and plays it back in matplotlib, one frame per step.
   Allocated blocks are red and free blocks are green. Each frame shows a fragmentation score:
   `1 − largest free block / total free bytes`.

## Run it

```sh
gcc -std=c11 -g driver.c myalloc.c -o sim
./sim                       # writes heap_trace.txt
pip install matplotlib
python heap_animator.py
```

The `Makefile` targets the UBC CPEN 212 test harness (`lib212alloc.a`), which only exists on
the course servers. Use the `gcc` command above to build anywhere else.
