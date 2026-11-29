#include "env.h"
#include "error.h"
#include "roots.h"
#include <stdio.h>

// set to a real env in main after heap_init since it needs to allocate
Object *global_env = NIL;

Object *make_env(Object *frame, Object *parent) {
    return make_cons(frame, parent);
}

Object *lookup(Object *env, Object *sym) {
    // innermost frame first so inner names hide outer ones
    for (Object *e = env; e != NIL; e = e->cons.cdr) {
        for (Object *p = e->cons.car; p != NIL; p = p->cons.cdr) {
            Object *pair = p->cons.car;
            if (pair->cons.car == sym) {
                return pair->cons.cdr;
            }
        }
    }
    fprintf(stderr, "error: unbound variable %s\n", sym->name);
    longjmp(error_jump, 1);
}

void define(Object *env, Object *sym, Object *val) {
    // already in the first frame, just overwrite it
    for (Object *p = env->cons.car; p != NIL; p = p->cons.cdr) {
        Object *pair = p->cons.car;
        if (pair->cons.car == sym) {
            pair->cons.cdr = val;
            return;
        }
    }

    // two allocations here so env and the new pair have to stay rooted
    push(&env);
    Object *pair = make_cons(sym, val);
    push(&pair);
    env->cons.car = make_cons(pair, env->cons.car);
    pop();
    pop();
}
