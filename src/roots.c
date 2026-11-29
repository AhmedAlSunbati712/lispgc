#include "roots.h"
#include "error.h"
#include <stdio.h>
#include <assert.h>
Stack stack = {.stack_depth = 0};

void push(Object **addr) {
    if (stack.stack_depth == MAX_STACK_OBJECTS) {
        fprintf(stderr, "error: root stack overflow\n");
        longjmp(error_jump, 1);
    }
    stack.stack[stack.stack_depth] = addr;
    stack.stack_depth += 1;
}

Object **pop(void) {
    assert(stack.stack_depth > 0);
    stack.stack_depth -= 1;
    Object** addr = stack.stack[stack.stack_depth];
    return addr;
}
int depth(void) {
    return stack.stack_depth;
}
void reset(int d) {
    assert(stack.stack_depth >= d);
    assert(d >= 0);
    stack.stack_depth = d;
}
