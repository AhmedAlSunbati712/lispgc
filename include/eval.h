#ifndef EVAL_H
#define EVAL_H
#include "obj.h"

// interns the special form names. call once after heap_init
void eval_init(void);

// evaluates x in env and returns the result. errors longjmp back to the repl
Object *eval(Object *x, Object *env);

#endif
