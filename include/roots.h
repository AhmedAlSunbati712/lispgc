#ifndef ROOTS_H
#define ROOTS_H
#include "obj.h"

#define MAX_STACK_OBJECTS 1024

typedef struct {
    Object **stack[MAX_STACK_OBJECTS];
    int stack_depth;
} Stack;

void push(Object **addr);
Object **pop(void);
int depth(void);
void reset(int d);

extern Stack stack;

#endif
