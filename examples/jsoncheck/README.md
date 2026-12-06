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
jsoncheck [--output check|compact|pretty|kind|keys|length|exists|jsonl] [--at POINTER] [--] FILE|-
jsoncheck --help
```

By default, a valid document produces no output and exits 0. Bad arguments exit 2.
Input and read errors exit 3 and put the filename and diagnostic on stderr.
Decoder positions count code points from zero.

`--output compact` writes the parsed value as compact JSON followed by LF.
`--output pretty` writes indented JSON followed by LF.

`--at POINTER` selects a nested value before checking or writing it. An
empty pointer selects the whole document. In each slash-separated token,
`~1` represents a slash and `~0` a tilde. Array indices start at zero.
For example, `--at /roles/0 --output compact` prints the first role.
The pointer uses the string syntax from [RFC 6901](https://www.rfc-editor.org/rfc/rfc6901.html).

`--output kind` writes the JSON kind of the selected value. Both integer
and floating-point values report `number`.
`--output keys` writes an object's keys as a JSON array in input order.
`--output length` counts the characters in a string, elements in an array,
or keys in an object. String length counts Unicode code points.

Pass `-` to read standard input. To open a literal file named `-`, pass `./-`.

`--output exists` writes `true` if the selected path exists, including
a path to `null`. A missing path writes `false`. Malformed pointers and
invalid input still produce an error.

`--output jsonl` encodes each element of a selected array as a compact JSON
value on its own line. An empty array produces no output.
