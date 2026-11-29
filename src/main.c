#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "error.h"
#include "obj.h"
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

    if (file_idx != argc) {
        char *filename = argv[file_idx];
        printf("file: %s\n", filename);
    } else {
        printf("REPL\n");
    }
    // Temporary test of the error jump
    // if (setjmp(error_jump) == 0) {
    //     error_jump_set = true;
    //     printf("before\n");
    //     printf("error: test\n");
    //     longjmp(error_jump, 1);
    //     printf("after\n"); // should never print
    // } else {
    //     printf("recovered\n");
    // }

    // Testing the error jump by overflowing the stack
    Object **entries = malloc(sizeof(Object*) * (MAX_STACK_OBJECTS + 1));
    if (setjmp(error_jump) == 0) {
        error_jump_set = true;

        // Now gonna execute the code that will cause the error
        for (int i = 0; i <= MAX_STACK_OBJECTS; i++) {
            entries[i] = malloc(sizeof(Object));
            push(&entries[i]);
        }
    } else {
        for (int i = 0; i <= MAX_STACK_OBJECTS; i++) {
            free(entries[i]);
        }
        free(entries);
        printf("recovered, depth = %d\n", depth());
        reset(0);
        printf("depth now after reset, depth = %d\n", depth());
    }


    printf("lispgc 0.0\n");
    return 0;
}
