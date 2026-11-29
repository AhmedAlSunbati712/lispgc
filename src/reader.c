#include "reader.h"
#include "error.h"
#include "roots.h"
#include "symbols.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TOKEN 256

Object eof_obj = { .tag = T_NIL };

static Object *read_from(FILE *in, int c);

// skips spaces and ; comments and returns the next char
static int next_char(FILE *in) {
    int c = getc(in);
    while (true) {
        if (c == ';') {
            while (c != '\n' && c != EOF) {
                c = getc(in);
            }
        } else if (isspace(c)) {
            c = getc(in);
        } else {
            return c;
        }
    }
}

// the ( was already read
static Object *read_list(FILE *in) {
    Object *head = NIL;
    Object *tail = NIL;
    push(&head);
    push(&tail);

    while (true) {
        int c = next_char(in);
        if (c == EOF) {
            fprintf(stderr, "error: unexpected end of input in a list\n");
            longjmp(error_jump, 1);
        }
        if (c == ')') {
            break;
        }

        // a . on its own means a dotted pair like (a . b)
        if (c == '.') {
            int d = getc(in);
            ungetc(d, in);
            if (d == EOF || isspace(d) || d == '(' || d == ')' || d == ';') {
                if (head == NIL) {
                    fprintf(stderr, "error: nothing before .\n");
                    longjmp(error_jump, 1);
                }
                int e = next_char(in);
                if (e == EOF || e == ')') {
                    fprintf(stderr, "error: nothing after .\n");
                    longjmp(error_jump, 1);
                }
                tail->cons.cdr = read_from(in, e);
                if (next_char(in) != ')') {
                    fprintf(stderr, "error: expected ) after the dotted tail\n");
                    longjmp(error_jump, 1);
                }
                break;
            }
        }

        // make_cons roots item so nothing allocates between these
        Object *item = read_from(in, c);
        Object *cell = make_cons(item, NIL);
        if (head == NIL) {
            head = cell;
        } else {
            tail->cons.cdr = cell;
        }
        tail = cell;
    }

    pop();
    pop();
    return head;
}

// c is the first char of the expression, already read
static Object *read_from(FILE *in, int c) {
    if (c == EOF) {
        return EOF_OBJ;
    }
    if (c == '(') {
        return read_list(in);
    }
    if (c == ')') {
        fprintf(stderr, "error: unexpected )\n");
        longjmp(error_jump, 1);
    }

    // 'x becomes (quote x)
    if (c == '\'') {
        int d = next_char(in);
        if (d == EOF) {
            fprintf(stderr, "error: nothing after '\n");
            longjmp(error_jump, 1);
        }
        Object *quoted = read_from(in, d);
        push(&quoted);
        Object *rest = make_cons(quoted, NIL);
        push(&rest);
        Object *quote = intern("quote");
        Object *form = make_cons(quote, rest);
        pop();
        pop();
        return form;
    }

    // anything else is a token: an int or a symbol
    char buf[MAX_TOKEN];
    int len = 0;
    // a token ends at a space, paren, comment or the end of input
    while (c != EOF && !isspace(c) && c != '(' && c != ')' && c != ';') {
        if (len == MAX_TOKEN - 1) {
            fprintf(stderr, "error: token too long\n");
            longjmp(error_jump, 1);
        }
        buf[len] = c;
        len += 1;
        c = getc(in);
    }
    ungetc(c, in);
    buf[len] = '\0';

    // an int is digits with an optional - in front. a lone - is a symbol
    int i = 0;
    if (buf[0] == '-' && len > 1) {
        i = 1;
    }
    bool is_int = true;
    for (int j = i; j < len; j++) {
        if (!isdigit((unsigned char)buf[j])) {
            is_int = false;
        }
    }
    if (is_int) {
        return make_int(strtol(buf, NULL, 10));
    }

    if (strcmp(buf, ".") == 0) {
        fprintf(stderr, "error: unexpected .\n");
        longjmp(error_jump, 1);
    }
    return intern(buf);
}

Object *read_obj(FILE *in) {
    return read_from(in, next_char(in));
}
