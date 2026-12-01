# lispgc

A small lisp interpreter in C with its own mark-and-sweep garbage collector. I wrote it for my COSC 59 final project. All lisp objects live in a heap I manage myself (a list of chunks of same-size cells), and when the heap runs out the collector frees whatever isn't reachable anymore.

The language is pretty small: integers, symbols, `()`, `t`, cons cells and closures, the special forms `quote`, `if`, `define` and `lambda`, and these built-ins: `+ - * = < cons car cdr eq? null?`

## Building

```
make          # debug build -> build/debug/lispgc
make final    # optimized build -> build/final/lispgc
make stress   # runs a gc on every allocation (good for finding missing roots)
make asan     # AddressSanitizer + UBSan build
make bench    # optimized build that prints gc stats at the end of a run
make test     # runs the tests on the debug, stress and asan builds
make clean
```

## Running it

**REPL mode:** run it without a file and type expressions at the `>` prompt. Ctrl-D quits.

```
$ ./build/debug/lispgc
> (define (sq x) (* x x))
sq
> (sq 5)
25
```

**File mode:** pass a `.scm` file and it evaluates every expression in it and prints each result.

```
$ ./build/debug/lispgc tests/cases/closures.scm
```

Errors (like an unbound variable) print a message and it just moves on to the next expression, in both modes.

## Command line flags

Flags have to come before the file name.

| Flag | What it does | Default |
|---|---|---|
| `--chunk-cells N` | number of cells in each heap chunk | 4096 |
| `--initial-chunks N` | how many chunks to start with | 1 |
| `--max-chunks N` | max number of chunks the heap can grow to (0 means no limit) | 0 |
| `--grow-threshold X` | after a gc, add chunks if more than this fraction of the heap is still live | 0.75 |
| `--grow-amount N` | how many chunks to add when growing | 1 |
| `--shrink-threshold X` | after a gc, free empty chunks if less than this fraction is live | 0.25 |
| `--min-spare-chunks N` | empty chunks to always keep around when shrinking | 1 |
| `--stress` | run a gc on every allocation | off |
| `--gc-verbose` | print one line per gc (live cells, % of the heap, chunks) | off |

The thresholds have to satisfy `0 <= shrink < grow <= 1`.

For example, this runs a file with a fixed heap of 8192 cells and prints every collection:

```
$ ./build/debug/lispgc --chunk-cells 8192 --max-chunks 1 --gc-verbose bench/live.scm
```

## Tests and benchmarks

The tests are scheme programs in `tests/cases/`, each with a `.expected` file. `make test` runs them all and compares the output.

The benchmarks are in `bench/`. Run them with:

```
make bench && ./bench/run_bench.sh
```

It prints tables for how heap size, the grow threshold and shrinking affect the number of collections and gc time.
