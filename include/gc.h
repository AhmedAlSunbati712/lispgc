#ifndef GC_H
#define GC_H

// marks everything reachable from the symbol table the global env and the root stack
void mark_roots(void);

// runs a full collection: mark then sweep
void gc(void);

#endif
