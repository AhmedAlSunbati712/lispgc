#ifndef READER_H
#define READER_H
#include <stdio.h>
#include "obj.h"

// returned at the end of the input. not NIL since () is a real input
extern Object eof_obj;
#define EOF_OBJ (&eof_obj)

// reads one expression from in. errors longjmp back to the repl
Object *read_obj(FILE *in);

#endif
