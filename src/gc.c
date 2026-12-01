#include "gc.h"
#include "env.h"
#include "heap.h"
#include "roots.h"
#include "symbols.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef GC_STATS
#include <time.h>
#endif

// marks x and everything reachable from it.
// loops on the last pointer instead of recursing so long lists don't use up the c stack
// this could still possibly overflow if we have a multiple-level nesting in a car chain
// something like ((((((((((((x)))))))))))). Could probably redesign this to resuse gray
// stack from the crafting interpreters book.
static void mark(Object *x) {
    while (!x->marked) {
        // a live object pointing at a free cell means something got swept too early
        if (x->tag == T_FREE) {
            fprintf(stderr, "gc bug: reached a free cell at %p\n", (void *)x);
            abort();
        }
        x->marked = true;

        if (x->tag == T_CONS) {
            mark(x->cons.car);
            x = x->cons.cdr;
        } else if (x->tag == T_CLOSURE) {
            mark(x->closure.params);
            mark(x->closure.body);
            x = x->closure.env;
        } else {
            // ints symbols prims () and t have no pointers to follow
            return;
        }
    }
}

void mark_roots(void) {
    mark(symbol_table);
    mark(global_env);
    // objects on the stack are also roots so lets make sure to mark those
    for (int i = 0; i < stack.stack_depth; i++) {
        mark(*stack.stack[i]);
    }
}

// walks every cell in every chunk. marked cells live and get unmarked for the next gc,
// everything else goes on a free list rebuilt from scratch. returns the number of live cells
static size_t sweep(void) {
    size_t n = heap.config->cells_per_chunk;
    size_t live = 0;
    heap.free_list = NULL;
    for (Chunk *chunk = heap.chunks; chunk != NULL; chunk = chunk->next) {
        chunk->live_after_sweep = 0;
        for (size_t i = 0; i < n; i++) {
            Object *cell = &chunk->cells[i];
            if (cell->marked) {
                cell->marked = false;
                chunk->live_after_sweep += 1;
                live += 1;
            } else {
                cell->tag = T_FREE;
                cell->next = heap.free_list;
                heap.free_list = cell;
            }
        }
    }
    return live;
}

// frees empty chunks, keeping min_spare_chunks of them and never going below initial_num_of_chunks.
// the free list runs through the freed chunks so it gets rebuilt from the chunks that are left
static void shrink(void) {
    size_t spare_kept = 0;
    Chunk *prev = NULL;
    Chunk *chunk = heap.chunks;
    while (chunk != NULL) {
        Chunk *next = chunk->next;
        bool free_it = false;
        if (chunk->live_after_sweep == 0) {
            if (spare_kept < heap.config->min_spare_chunks) {
                spare_kept += 1;
            } else if (heap.num_chunks > heap.config->initial_num_of_chunks) {
                free_it = true;
            }
        }

        if (free_it) {
            // unlink it from the chunk list
            if (prev == NULL) {
                heap.chunks = next;
            } else {
                prev->next = next;
            }
            free(chunk);
            heap.num_chunks -= 1;
        } else {
            prev = chunk;
        }
        chunk = next;
    }

    // rebuild the free list from the chunks that are left
    size_t n = heap.config->cells_per_chunk;
    heap.free_list = NULL;
    for (chunk = heap.chunks; chunk != NULL; chunk = chunk->next) {
        for (size_t i = 0; i < n; i++) {
            Object *cell = &chunk->cells[i];
            if (cell->tag == T_FREE) {
                cell->next = heap.free_list;
                heap.free_list = cell;
            }
        }
    }
}

#ifdef GC_STATS
// only in the bench build
static size_t total_gcs = 0;
static size_t peak_chunks = 0;
static double gc_seconds = 0;
#endif

void gc(void) {
#ifdef GC_STATS
    clock_t start = clock();
#endif
    mark_roots();
    size_t live = sweep();

    // how full the heap is after collecting decides if it grows or shrinks
    size_t total = heap.num_chunks * heap.config->cells_per_chunk;
    double ratio = (double)live / (double)total;
    if (ratio > heap.config->grow_threshold) {
        // nearly full even after a gc, so add room before it starts thrashing
        for (size_t i = 0; i < heap.config->grow_amount; i++) {
            if (!heap_add_chunk()) {
                break;
            }
        }
    } else if (ratio < heap.config->shrink_threshold) {
        // mostly empty so give some chunks back
        shrink();
    }

#ifdef GC_STATS
    total_gcs += 1;
    gc_seconds += (double)(clock() - start) / CLOCKS_PER_SEC;
    if (heap.num_chunks > peak_chunks) {
        peak_chunks = heap.num_chunks;
    }
#endif

    if (heap.config->gc_verbose) {
        fprintf(stderr, "gc: %zu live (%.0f%%), %zu chunks after\n", live, ratio * 100, heap.num_chunks);
    }
}

#ifdef GC_STATS
void gc_print_stats(void) {
    // the heap can also grow in alloc between gcs so check it once more
    if (heap.num_chunks > peak_chunks) {
        peak_chunks = heap.num_chunks;
    }
    fprintf(stderr, "stats: gcs=%zu peak_chunks=%zu final_chunks=%zu gc_ms=%.2f\n",
            total_gcs, peak_chunks, heap.num_chunks, gc_seconds * 1000);
}
#endif
