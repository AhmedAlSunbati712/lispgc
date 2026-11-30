#include "prims.h"
#include "env.h"
#include "error.h"
#include "symbols.h"
#include <stdio.h>

// every prim gets args as an already evaluated list like (1 2).
// the caller keeps args rooted so prims only have to worry about what they make

// number of items in a list
static int count(Object *args) {
    int n = 0;
    for (Object *p = args; p->tag == T_CONS; p = p->cons.cdr) {
        n += 1;
    }
    return n;
}

// (+ 1 2 3) -> 6 and (+) -> 0
static Object *prim_add(Object *args) {
    long sum = 0;
    for (Object *p = args; p != NIL; p = p->cons.cdr) {
        if (p->cons.car->tag != T_INT) {
            fprintf(stderr, "error: + needs ints\n");
            longjmp(error_jump, 1);
        }
        sum += p->cons.car->value;
    }
    return make_int(sum);
}

// (* 2 3) -> 6 and (*) -> 1
static Object *prim_mul(Object *args) {
    long product = 1;
    for (Object *p = args; p != NIL; p = p->cons.cdr) {
        if (p->cons.car->tag != T_INT) {
            fprintf(stderr, "error: * needs ints\n");
            longjmp(error_jump, 1);
        }
        product *= p->cons.car->value;
    }
    return make_int(product);
}

// (- 5) -> -5 and (- 10 3 2) -> 5
static Object *prim_sub(Object *args) {
    if (count(args) == 0) {
        fprintf(stderr, "error: - needs at least one argument\n");
        longjmp(error_jump, 1);
    }
    for (Object *p = args; p != NIL; p = p->cons.cdr) {
        if (p->cons.car->tag != T_INT) {
            fprintf(stderr, "error: - needs ints\n");
            longjmp(error_jump, 1);
        }
    }
    long first = args->cons.car->value;
    if (args->cons.cdr == NIL) {
        return make_int(-first);
    }
    long result = first;
    for (Object *p = args->cons.cdr; p != NIL; p = p->cons.cdr) {
        result -= p->cons.car->value;
    }
    return make_int(result);
}

// (< 1 2) -> t
static Object *prim_less(Object *args) {
    if (count(args) != 2 || args->cons.car->tag != T_INT || args->cons.cdr->cons.car->tag != T_INT) {
        fprintf(stderr, "error: < needs two ints\n");
        longjmp(error_jump, 1);
    }
    if (args->cons.car->value < args->cons.cdr->cons.car->value) {
        return TRUE;
    }
    return NIL;
}

// (= 2 2) -> t
static Object *prim_num_eq(Object *args) {
    if (count(args) != 2 || args->cons.car->tag != T_INT || args->cons.cdr->cons.car->tag != T_INT) {
        fprintf(stderr, "error: = needs two ints\n");
        longjmp(error_jump, 1);
    }
    if (args->cons.car->value == args->cons.cdr->cons.car->value) {
        return TRUE;
    }
    return NIL;
}

// (cons 1 2) -> (1 . 2)
static Object *prim_cons(Object *args) {
    if (count(args) != 2) {
        fprintf(stderr, "error: cons needs two arguments\n");
        longjmp(error_jump, 1);
    }
    return make_cons(args->cons.car, args->cons.cdr->cons.car);
}

// (car '(1 2)) -> 1
static Object *prim_car(Object *args) {
    if (count(args) != 1 || args->cons.car->tag != T_CONS) {
        fprintf(stderr, "error: car needs one list\n");
        longjmp(error_jump, 1);
    }
    return args->cons.car->cons.car;
}

// (cdr '(1 2)) -> (2)
static Object *prim_cdr(Object *args) {
    if (count(args) != 1 || args->cons.car->tag != T_CONS) {
        fprintf(stderr, "error: cdr needs one list\n");
        longjmp(error_jump, 1);
    }
    return args->cons.car->cons.cdr;
}

// same object. works for symbols and (). use = for ints since each int is its own cell
static Object *prim_eq(Object *args) {
    if (count(args) != 2) {
        fprintf(stderr, "error: eq? needs two arguments\n");
        longjmp(error_jump, 1);
    }
    if (args->cons.car == args->cons.cdr->cons.car) {
        return TRUE;
    }
    return NIL;
}

// (null? '()) -> t
static Object *prim_null(Object *args) {
    if (count(args) != 1) {
        fprintf(stderr, "error: null? needs one argument\n");
        longjmp(error_jump, 1);
    }
    if (args->cons.car == NIL) {
        return TRUE;
    }
    return NIL;
}

// intern first then make the prim. the symbol is safe since the symbol table
// keeps it alive, and nothing allocates between make_prim and define
static void add_prim(const char *name, PrimFn fn) {
    Object *sym = intern(name);
    Object *prim = make_prim(fn, name);
    define(global_env, sym, prim);
}

void prims_init(void) {
    add_prim("+", prim_add);
    add_prim("-", prim_sub);
    add_prim("*", prim_mul);
    add_prim("<", prim_less);
    add_prim("=", prim_num_eq);
    add_prim("cons", prim_cons);
    add_prim("car", prim_car);
    add_prim("cdr", prim_cdr);
    add_prim("eq?", prim_eq);
    add_prim("null?", prim_null);

    // so programs can write t
    define(global_env, intern("t"), TRUE);
}
