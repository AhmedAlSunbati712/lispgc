#include "gc.h"
#include "env.h"
#include "heap.h"
#include "roots.h"
#include "symbols.h"
#include <stdio.h>
#include <stdlib.h>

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

void gc(void) {
    mark_roots();
    size_t live = sweep();
    if (heap.config->gc_verbose) {
        size_t total = heap.num_chunks * heap.config->cells_per_chunk;
        fprintf(stderr, "gc: %zu live, %zu free, %zu chunks\n", live, total - live, heap.num_chunks);
    }
}
