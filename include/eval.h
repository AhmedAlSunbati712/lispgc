#ifndef EVAL_H
#define EVAL_H
#include "obj.h"

// evaluates x in env and returns the result. errors longjmp back to the repl
Object *eval(Object *x, Object *env);

#endif
