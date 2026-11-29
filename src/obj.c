#include "obj.h"
#include "heap.h"
#include "roots.h"

Object nil_obj = { .tag = T_NIL };
Object true_obj = { .tag = T_TRUE };

Object *make_int(long value) {
    Object *obj = alloc(T_INT);
    obj->value = value;
    return obj;
}

Object *make_cons(Object *car, Object *cdr) {
    // root the args so the gc can see them during alloc
    push(&car);
    push(&cdr);
    Object *obj = alloc(T_CONS);
    obj->cons.car = car;
    obj->cons.cdr = cdr;
    pop();
    pop();
    return obj;
}

// name has to stay alive forever since symbols are never freed
Object *make_symbol(char *name) {
    Object *obj = alloc(T_SYMBOL);
    obj->name = name;
    return obj;
}

Object *make_prim(PrimFn fn, const char *name) {
    Object *obj = alloc(T_PRIM);
    obj->prim.fn = fn;
    obj->prim.name = name;
    return obj;
}

Object *make_closure(Object *params, Object *body, Object *env) {
    push(&params);
    push(&body);
    push(&env);
    Object *obj = alloc(T_CLOSURE);
    obj->closure.params = params;
    obj->closure.body = body;
    obj->closure.env = env;
    pop();
    pop();
    pop();
    return obj;
}
