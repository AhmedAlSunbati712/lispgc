#ifndef OBJECT_H
#define OBJECT_H
#include <stdbool.h>
typedef enum {
    T_FREE,
    T_NIL,
    T_TRUE,
    T_INT,
    T_SYMBOL,
    T_CONS,
    T_PRIM,
    T_CLOSURE
} Tag;

typedef struct Object Object;
typedef Object *(*PrimFn)(Object *args); // pointer to a primitive/built-in function like '+' or 'cons'

struct Object{
    Tag tag;
    bool marked;
    union {
        struct {Object *car;  Object *cdr;} cons; // For T_CONS
        long value; // For T_INT
        char *name; // T_SYMBOL
        Object *next; // T_FREE
        struct { PrimFn fn; const char *name; } prim; // T_prim
        struct {Object *params; Object *body; Object *env;} closure; // T_CLOSURE
    };
};

extern Object nil_obj;
extern Object true_obj;

// every constructor will root its own arguments
// before calling alloc, so callers don't have to root them for the call.
// the returned object is not rooted the caller roots it if it allocates again.

Object *make_int(long value);
Object *make_cons(Object *car, Object *cdr);
Object *make_symbol(char *name); // only the symbol table should call this
Object *make_prim(PrimFn fn, const char *name);
Object *make_closure(Object *params, Object *body, Object *env);


#define NIL (&nil_obj)
#define TRUE (&true_obj)
#endif
