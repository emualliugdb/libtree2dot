# libtree2dot

Converts [`libtree`](https://github.com/haampie/libtree) output to [Graphviz](https://graphviz.org/) DOT format.

Shared libraries that appear more than once in the tree are deduplicated into a single node, turning the tree into a proper directed graph.

## Usage

```sh
libtree <binary> | libtree2dot | dot -Tsvg -o deps.svg
```

Or from a saved file:

```sh
libtree2dot output.txt | dot -Tpng -o deps.png
```

Node names have their path prefix and `.so.N` version suffix stripped, so `/usr/lib/libfoo.so.3` becomes `libfoo`.

## Build

```sh
make
make install        # installs to /usr/local/bin by default
make install PREFIX=/usr
```

Requires only a C99 compiler and standard POSIX headers (`libgen.h` for `basename`).

## Limits

| Constant    | Default | Meaning                    |
|-------------|---------|----------------------------|
| `MAX_NODES` | 4096    | Distinct library names     |
| `MAX_EDGES` | 16384   | Distinct dependency edges  |
| `MAX_DEPTH` | 256     | Maximum nesting depth      |
| `MAX_NAME`  | 512     | Maximum name length        |

These can be overridden at compile time:

```sh
make CFLAGS="-O2 -DMAX_NODES=8192"
```
