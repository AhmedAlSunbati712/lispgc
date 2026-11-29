#ifndef SYMBOLS_H
#define SYMBOLS_H
#include "obj.h"

// list of every symbol made so far. the gc marks it directly as a global root
extern Object *symbol_table;

// returns the one symbol with this name, making it if it doesn't exist yet
Object *intern(const char *name);

#endif
