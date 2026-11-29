#ifndef HEAP_H
#define HEAP_H
#include <stdbool.h>
#include <stddef.h>
#include "config.h"
#include "obj.h"

// A chunk is just a block of cells linked to the next one
typedef struct Chunk Chunk;
struct Chunk {
    Chunk *next;
    size_t live_after_sweep; // cells that survived the last sweep. if it's 0, the chunk can be freed
    Object cells[]; // cells_per_chunk cells
};

typedef struct {
    const Config *config;
    Chunk *chunks; // head of the chunk list
    Object *free_list; // head of the free list
    size_t num_chunks;
} Heap;

extern Heap heap;

void heap_init(const Config *c);

// Adds one chunk and puts its cells on the free list.
// Returns false if max_num_of_chunks is reached or malloc fails.
bool heap_add_chunk(void);

// returns a fresh cell with the given tag and every pointer field set to NIL.
// prints an error and longjmps if the heap is out of memory.
Object *alloc(Tag tag);

// frees every chunk.
void heap_teardown(void);

// true if p points at the start of a cell inside some chunk.
bool heap_contains(Object *p);

#endif
