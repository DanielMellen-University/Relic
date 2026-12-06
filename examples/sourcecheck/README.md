# sourcecheck

Check Relic sources for syntax and scope diagnostics. The program builds
with the C-only compiler and uses the same analysis as the self-hosted
checker.

## Build and run

```sh
cmake -S examples/sourcecheck -B build-sourcecheck -DCMAKE_BUILD_TYPE=Release
cmake --build build-sourcecheck
ctest --test-dir build-sourcecheck --output-on-failure
./build-sourcecheck/sourcecheck src/main.relic src/config.relic
```

A regular top-level build places the executable in `build/examples/sourcecheck/`.
A clean file prints nothing. Text reports go to stderr with one-based lines
and columns. Exit status 0 means clean, 1 means syntax or scope diagnostics,
and 2 means an argument or read error.

Use `--format json` to write the diagnostic array to stdout. Each record
includes the path, severity, line, column, inclusive end column, message,
and optional hint. Positions are `null` when a file cannot be read. Invalid
UTF-8 in paths or messages is replaced with the Unicode replacement character.

Pass a directory to check its immediate `.relic` files in name order.
Explicit file arguments can have any extension.

`--depth N` visits up to N levels of subdirectories. The default is 0.
Set N between 0 and 32 to bound the scan, including through directory links.

Repeat `--exclude NAME` to skip exact entry names during scans, such as
`--exclude build --exclude .git`. Explicit file arguments are still checked.

Paths are sorted by their spelling. Overlapping inputs with the same
path string are checked once, followed by diagnostics in source order.
