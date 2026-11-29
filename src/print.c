#include "print.h"
#include <stdio.h>

void print_obj(Object *x) {
    switch (x->tag) {
    case T_NIL:
        printf("()");
        break;
    case T_TRUE:
        printf("t");
        break;
    case T_INT:
        printf("%ld", x->value);
        break;
    case T_SYMBOL:
        printf("%s", x->name);
        break;
    case T_PRIM:
        printf("#<prim %s>", x->prim.name);
        break;
    case T_CLOSURE:
        printf("#<closure>");
        break;
    case T_FREE:
        // should never happen, means something points at a swept cell
        printf("#<free>");
        break;
    case T_CONS:
        printf("(");
        print_obj(x->cons.car);
        // keep printing while the cdr is another cons
        Object *p = x->cons.cdr;
        while (p->tag == T_CONS) {
            printf(" ");
            print_obj(p->cons.car);
            p = p->cons.cdr;
        }
        // list didn't end in nil so it's a dotted pair like (a . b)
        if (p != NIL) {
            printf(" . ");
            print_obj(p);
        }
        printf(")");
        break;
    }
}
