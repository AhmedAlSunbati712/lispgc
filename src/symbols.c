#include "symbols.h"
#include <stdlib.h>
#include <string.h>

Object *symbol_table = NIL;

Object *intern(const char *name) {
    // already made, return the same one
    for (Object *p = symbol_table; p != NIL; p = p->cons.cdr) {
        Object *sym = p->cons.car;
        if (strcmp(sym->name, name) == 0) {
            return sym;
        }
    }

    // new name
    char *copy = malloc(strlen(name) + 1);
    strcpy(copy, name);

    // make_cons roots sym during its alloc so this is safe
    Object *sym = make_symbol(copy);
    symbol_table = make_cons(sym, symbol_table);
    return sym;
}
