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
