# jsoncheck

Validate JSON exports or application settings from the command line. The
program uses Relic's `std/json` decoder and reads a UTF-8 file in full.

## Build and run

Run these commands from the Relic root with CMake and a C99 compiler.

```sh
cmake -S examples/jsoncheck -B build-jsoncheck -DCMAKE_BUILD_TYPE=Release
cmake --build build-jsoncheck
ctest --test-dir build-jsoncheck --output-on-failure
./build-jsoncheck/jsoncheck settings.json
```

A regular top-level build places the executable in `build/examples/jsoncheck/`.
Use `--` before a filename that begins with a hyphen.

## Usage

```text
jsoncheck [--] FILE
jsoncheck --help
```

A valid document produces no output and exits 0. Bad arguments exit 2.
Input and read errors exit 3 and put the filename and diagnostic on stderr.
Decoder positions count code points from zero.
