#ifndef ENV_H
#define ENV_H
#include "obj.h"

// an env is (frame . parent) and a frame is a list of (sym . value) pairs

// the top level env. the gc marks it directly as a global root
extern Object *global_env;

// returns a new env whose first frame is frame
Object *make_env(Object *frame, Object *parent);

// returns the value of sym. prints an error and longjmps if it's unbound
Object *lookup(Object *env, Object *sym);

// binds sym to val in the first frame of env, overwriting it if it's already there
void define(Object *env, Object *sym, Object *val);

#endif
