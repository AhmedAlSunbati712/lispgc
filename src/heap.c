#include "heap.h"
#include "error.h"
#include "gc.h"
#include <stdio.h>
#include <stdlib.h>
Heap heap = {.config = NULL, .chunks = NULL, .free_list = NULL, .num_chunks = 0};

void heap_init(const Config *c) {
    heap.config = c;
    for (size_t i = 0; i < c->initial_num_of_chunks; i++) {
        if (!heap_add_chunk()) {
            // no setjmp yet at startup so we just exit
            fprintf(stderr, "error: could not create the initial chunks\n");
            exit(1);
        }
    }
}

bool heap_add_chunk(void) {
    size_t max = heap.config->max_num_of_chunks;
    if (max != 0 && heap.num_chunks == max) {
        return false;
    }

    size_t n = heap.config->cells_per_chunk;
    Chunk *chunk = malloc(sizeof(Chunk) + n * sizeof(Object));
    if (chunk == NULL) {
        return false;
    }
    chunk->live_after_sweep = 0;

    // every cell is free and gets pushed on the free list
    for (size_t i = 0; i < n; i++) {
        Object *cell = &chunk->cells[i];
        cell->tag = T_FREE;
        cell->marked = false;
        cell->next = heap.free_list;
        heap.free_list = cell;
    }

    // link the chunk into the chunk list
    chunk->next = heap.chunks;
    heap.chunks = chunk;
    heap.num_chunks += 1;
    return true;
}

Object *alloc(Tag tag) {
    // stress mode collects on every alloc so a missing root shows up right away
    if (heap.config->stress) {
        gc();
    }
    // out of cells: try a gc first and only grow if it didn't free anything
    if (heap.free_list == NULL) {
        gc();
    }
    if (heap.free_list == NULL) {
        if (!heap_add_chunk()) {
            fprintf(stderr, "error: out of memory\n");
            longjmp(error_jump, 1);
        }
    }

    Object *cell = heap.free_list;
    heap.free_list = cell->next;

    cell->tag = tag;
    cell->marked = false;
    cell->closure.params = NIL;
    cell->closure.body = NIL;
    cell->closure.env = NIL;
    return cell;
}

void heap_teardown(void) {
    Chunk *chunk = heap.chunks;
    while (chunk != NULL) {
        Chunk *next = chunk->next;
        free(chunk);
        chunk = next;
    }
    heap.chunks = NULL;
    heap.free_list = NULL;
    heap.num_chunks = 0;
}

bool heap_contains(Object *p) {
    size_t n = heap.config->cells_per_chunk;
    for (Chunk *chunk = heap.chunks; chunk != NULL; chunk = chunk->next) {
        char *start = (char *)chunk->cells;
        char *end = (char *)(chunk->cells + n);
        char *addr = (char *)p;
        if (addr >= start && addr < end) {
            // has to be the start of a cell and not the middle of one
            return (addr - start) % sizeof(Object) == 0;
        }
    }
    return false;
}
