#include <stdio.h>
#include "config.h"
#include "env.h"
#include "error.h"
#include "eval.h"
#include "gc.h"
#include "heap.h"
#include "prims.h"
#include "print.h"
#include "reader.h"
#include "roots.h"
int main(int argc, char **argv) {
    Config config;
    config_defaults(&config);

    int file_idx = config_parse(&config, argc, argv);
    if (file_idx == -1) {
        return 1;
    }

    int rv = config_validate(&config);
    if (!rv) {
        return 1;
    }

    // read from the file if there is one, otherwise from the keyboard
    FILE *in = stdin;
    bool is_repl = true;
    if (file_idx != argc) {
        in = fopen(argv[file_idx], "r");
        if (in == NULL) {
            fprintf(stderr, "error: could not open %s\n", argv[file_idx]);
            return 1;
        }
        is_repl = false;
    }

    heap_init(&config);
    global_env = make_env(NIL, NIL);
    eval_init();
    prims_init();

    int d = depth();
    while (true) {
        // errors jump back here. drop the roots the error left on the stack
        if (setjmp(error_jump) != 0) {
            reset(d);
        }
        error_jump_set = true;

        if (is_repl) {
            printf("> ");
            fflush(stdout);
        }

        Object *x = read_obj(in);
        if (x == EOF_OBJ) {
            break;
        }
        print_obj(eval(x, global_env));
        printf("\n");
    }

    if (is_repl) {
        printf("\n");
    } else {
        fclose(in);
    }
#ifdef GC_STATS
    gc_print_stats();
#endif
    heap_teardown();
    return 0;
}
