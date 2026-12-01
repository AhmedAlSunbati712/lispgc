#ifndef GC_H
#define GC_H

// marks everything reachable from the symbol table the global env and the root stack
void mark_roots(void);

// runs a full collection: mark then sweep
void gc(void);

#ifdef GC_STATS
// bench build only: one line to stderr with totals for the whole run
void gc_print_stats(void);
#endif

#endif
