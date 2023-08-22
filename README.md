# cdbc

A C library for parsing Vector DBC (CAN database) files.

The parser reports every grammar production it recognizes through a
single callback (`struct cdbc_callbacks.on_event`), tagged by
`enum cdbc_event_kind`. A default implementation of this callback is
provided (`cdbc_init_default_ast_callbacks`) that builds an in-memory
`struct cdbc_network` tree, so most users don't need to write callbacks
by hand.

## Building

Requires CMake >= 3.12 and a C11/C++17 compiler.

```sh
cmake -S . -B build
cmake --build build
```

This builds `libcdbc` as a shared library. Public headers are under
`include/cdbc`.

## Usage

```c
#include <cdbc/cdbc.h>

struct cdbc_network net = {0};
struct cdbc_callbacks cbs = {0};
cdbc_init_default_ast_callbacks(&cbs);

struct cdbc_result res = {0};
if (cdbc_dbc_from_memory(dbc_source, &net, &cbs, &res) != cdbc_OK) {
    fprintf(stderr, "%s\n", res.errstr);
}

// ... use net.msgs, net.bu_nodes, etc. ...

cdbc_dbc_free(&net);
```

See `include/cdbc/cdbc.h` for the full data model (messages, signals,
value tables, attributes, comments, ...) and `enum cdbc_event_kind` for
the list of events the parser emits.

## Testing

```sh
cmake -S . -B build -DCDBC_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The test suite covers every DBC construct individually
(`tests/test_*.cpp`) and parses a corpus of real-world `.dbc` files
vendored from [cantools](https://github.com/cantools/cantools)
(`tests/data/dbc`). A few files in that corpus exercise DBC extensions
this parser does not yet implement; they are listed explicitly in
`tests/test_CantoolsCorpus.cpp`.

## CI

GitHub Actions builds and runs the test suite on Ubuntu for every push
and pull request (`.github/workflows/ci.yml`).
