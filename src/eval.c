#include "eval.h"
#include "env.h"
#include "error.h"
#include "roots.h"
#include "symbols.h"
#include <stdio.h>

// the special form names, interned once so eval can compare with ==
static Object *sym_quote = NIL;
static Object *sym_if = NIL;
static Object *sym_define = NIL;
static Object *sym_lambda = NIL;

void eval_init(void) {
    sym_quote = intern("quote");
    sym_if = intern("if");
    sym_define = intern("define");
    sym_lambda = intern("lambda");
}

Object *eval(Object *x, Object *env) {
    // ints, (), t, prims and closures evaluate to themselves
    if (x->tag != T_SYMBOL && x->tag != T_CONS) {
        return x;
    }
    if (x->tag == T_SYMBOL) {
        return lookup(env, x);
    }

    // x is a list like (op args...). evaluating parts of it can allocate
    // so x and env have to stay rooted until we're done so they dont get collected by the gc
    push(&x);
    push(&env);
    Object *result = NIL;
    Object *op = x->cons.car;
    Object *args = x->cons.cdr;

    if (op == sym_quote) {
        // (quote d) gives back d without evaluating it
        if (args->tag != T_CONS) {
            fprintf(stderr, "error: quote needs an argument\n");
            longjmp(error_jump, 1);
        }
        result = args->cons.car;
    } else if (op == sym_if) {
        // (if c a b). b is optional
        if (args->tag != T_CONS || args->cons.cdr->tag != T_CONS) {
            fprintf(stderr, "error: if needs a condition and a then branch\n");
            longjmp(error_jump, 1);
        }
        Object *cond = eval(args->cons.car, env);
        Object *branches = args->cons.cdr;
        // anything that isn't () counts as true
        if (cond != NIL) {
            result = eval(branches->cons.car, env);
        } else if (branches->cons.cdr->tag == T_CONS) {
            result = eval(branches->cons.cdr->cons.car, env);
        }
    } else if (op == sym_define) {
        // (define name expr) or the shorthand (define (name params...) body)
        if (args->tag != T_CONS || args->cons.cdr->tag != T_CONS) {
            fprintf(stderr, "error: define needs a name and a value\n");
            longjmp(error_jump, 1);
        }
        Object *target = args->cons.car;
        Object *expr = args->cons.cdr->cons.car;
        Object *name = target;
        Object *val = NIL;
        if (target->tag == T_CONS) {
            // the shorthand is just (define name (lambda (params...) body))
            name = target->cons.car;
            if (name->tag != T_SYMBOL) {
                fprintf(stderr, "error: define needs a symbol as the name\n");
                longjmp(error_jump, 1);
            }
            val = make_closure(target->cons.cdr, expr, env);
        } else {
            if (name->tag != T_SYMBOL) {
                fprintf(stderr, "error: define needs a symbol as the name\n");
                longjmp(error_jump, 1);
            }
            val = eval(expr, env);
        }
        // define roots val itself and name is part of x which is rooted
        define(env, name, val);
        result = name;
    } else if (op == sym_lambda) {
        // (lambda (params...) body). the body isn't evaluated until it's called
        if (args->tag != T_CONS || args->cons.cdr->tag != T_CONS) {
            fprintf(stderr, "error: lambda needs params and a body\n");
            longjmp(error_jump, 1);
        }
        result = make_closure(args->cons.car, args->cons.cdr->cons.car, env);
    } else {
        // a function call like (f 1 2)
        Object *fn = eval(op, env);
        push(&fn);

        // evaluate the args into a new list (1 2). vals and tail have to stay
        // rooted since every eval and cons can allocate
        Object *vals = NIL;
        Object *tail = NIL;
        push(&vals);
        push(&tail);
        for (Object *p = args; p->tag == T_CONS; p = p->cons.cdr) {
            Object *v = eval(p->cons.car, env);
            Object *cell = make_cons(v, NIL);
            if (vals == NIL) {
                vals = cell;
            } else {
                tail->cons.cdr = cell;
            }
            tail = cell;
        }

        if (fn->tag == T_PRIM) {
            // built in function written in c
            result = fn->prim.fn(vals);
        } else if (fn->tag == T_CLOSURE) {
            // pair each param with its value, like ((a . 1) (b . 2))
            Object *frame = NIL;
            push(&frame);
            Object *params = fn->closure.params;
            Object *v = vals;
            while (params->tag == T_CONS && v->tag == T_CONS) {
                Object *pair = make_cons(params->cons.car, v->cons.car);
                frame = make_cons(pair, frame);
                params = params->cons.cdr;
                v = v->cons.cdr;
            }
            // one of them ran out first
            if (params != NIL || v != NIL) {
                fprintf(stderr, "error: wrong number of arguments\n");
                longjmp(error_jump, 1);
            }

            // the parent is the env the lambda was made in, not the caller's env
            Object *new_env = make_env(frame, fn->closure.env);
            result = eval(fn->closure.body, new_env);
            pop();
        } else {
            fprintf(stderr, "error: not a function\n");
            longjmp(error_jump, 1);
        }

        pop();
        pop();
        pop();
    }

    pop();
    pop();
    return result;
}
