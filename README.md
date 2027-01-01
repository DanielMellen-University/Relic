# Relic

[![CI](https://github.com/DanielMellen-University/Relic/actions/workflows/ci.yml/badge.svg)](https://github.com/DanielMellen-University/Relic/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Relic is a small programming language built from scratch. You write a
program in Relic, and Relic turns it into C, so the result is a normal
native program that needs no interpreter at run time.

The compiler itself is written in Relic. A fresh checkout builds it with
only a C compiler and CMake: no C++ compiler, no downloaded dependencies.
An optional C++ host is kept as a reference and provides the REPL.

Relic exists to write [MONOLITH 2](https://github.com/DanielMellen-University/M0N0LITH-2),
a desktop environment whose shell and apps are Relic programs. It is a
real, tested language first and a portfolio piece second: the test suite
and the examples in this repo are the evidence for every claim below.

This repo is the language only: the compiler to C and its C runtime, the C++ host, the standard library, the self-hosted lexer, parser and interpreter, tests, tools, examples and docs. The MONOLITH 2 desktop and its apps are written in Relic in their own repo, [M0N0LITH-2](https://github.com/DanielMellen-University/M0N0LITH-2).

## Contents

- [Status](#status)
- [Highlights](#highlights)
- [Demo](#demo)
- [A taste](#a-taste)
- [How it fits together](#how-it-fits-together)
- [Repo layout](#repo-layout)
- [Build](#build)
- [How the bootstrap works](#how-the-bootstrap-works)
- [Examples to try](#examples-to-try)
- [Format](#format)
- [Relic in five minutes](#relic-in-five-minutes)
- [Standard library at a glance](#standard-library-at-a-glance)
- [Design choices](#design-choices)
- [Testing](#testing)
- [Limits and non-goals](#limits-and-non-goals)
- [Docs](#docs)
- [Questions](#questions)
- [Contributing](#contributing)
- [License](#license)

## Status

Version **1.0.53**. Relic 1.0 was tagged `v1.0.0` (MIT). What it has now:

- The language with modules, a standard library (strings, lists, maps, math, files, paths, json, csv, os, time, seeded random numbers `std/random`, an in-memory filesystem `std/vfs`, graphics, text, io, result and udp) and UTF-8 strings.
- A compiler written in Relic (`selfhost/cgen.relic`, [CGEN.md](docs/CGEN.md)) that turns Relic into C for the runtime in `runtime/c/` ([C-RUNTIME.md](docs/C-RUNTIME.md)). It compiles itself, and its own C is committed in `bootstrap/`, so the default build needs only a C compiler.
- An optional C++ host with a tree-walker, a bytecode VM (the default engine), the REPL and SDL2 graphics. Compiled programs get the same graphics with `-DRELIC_C_SDL=ON`.
- A lexer, parser, interpreter, `relic check` and REPL written in Relic (`selfhost/`). The interpreter can run a program inside another, with its output captured, a step limit, refused built-ins, modules read from elsewhere and input fed line by line; MONOLITH 2's IDE runs programs that way (1.0.44 and 1.0.45).
- Searching, building a string with `x = x + t` and taking items off the front of a list take time in line with their size, and sorting n log n, not the square of it (1.0.42 and 1.0.43).

The [changelog](CHANGELOG.md) has every version and the [roadmap](docs/ROADMAP.md) what is next.

## Highlights

- **Compiles to C.** `relicc` turns a Relic program into C99 that links
  against a small runtime in `runtime/c/`. The output is a standalone
  executable, not a script that needs Relic installed.
- **Self-hosting.** The compiler (`selfhost/cgen.relic`), lexer, parser,
  checker, REPL and interpreter are written in Relic. The compiler
  compiles itself, and CI checks that the committed bootstrap C is the
  same C the current compiler writes.
- **C only by default.** The default build needs a C99 compiler and
  CMake 3.16 or newer. CI proves it on Alpine with no C++ compiler
  installed, and on Linux and Windows.
- **A standard library in Relic.** Strings, lists, maps, math, files,
  paths, JSON, CSV, OS, time, seeded random, an in-memory filesystem,
  graphics, text, IO, result and UDP, all in `std/` (see
  [STDLIB.md](docs/STDLIB.md)).
- **Readable on purpose.** Indented blocks, no braces or semicolons,
  `and` / `or` / `not` as words, string interpolation with `{name}`,
  and errors that name the file, line and column.
- **Checked by tests.** The default build registers 1,000 CTest tests,
  including 832 golden programs in `tests/golden/` that are compiled
  to C, built and run against their expected output or expected error.

## Demo

![Terminal recording: a Relic program compiled to C, built and run, then the word-count example compiled and run the same way](docs/demo.svg)

That is a real recording from a clean checkout: `relicc` turns
`hello.relic` into C, a C compiler builds it against the runtime, and
the result runs on its own. The second half does the same for
`examples/word_count.relic`, which uses the standard library.
[DEMO.md](docs/DEMO.md) says how the recording was made and how to
redo it.

## A taste

```
fun greet(who)
    print("hello {who}")

for name in ["Ada", "Linus", "Grace"]
    greet(name)
```

## How it fits together

```mermaid
flowchart LR
    src["your program<br/>.relic"] --> relicc["relicc<br/>compiler, written in Relic"]
    relicc --> c["generated C99"]
    c --> cc["C compiler"]
    rt["runtime/c<br/>C99 runtime"] --> cc
    cc --> exe["native executable"]
    boot["bootstrap/cgen.c<br/>committed C"] --> relicc
    host["optional C++ host<br/>VM, tree-walker, REPL"] -.-> src
    std["std/<br/>standard library in Relic"] --> relicc
```

The default path is the top row: Relic source in, native executable out.
The committed C in `bootstrap/` is how the compiler builds itself from a
clean checkout. The C++ host is optional; it runs programs directly, has
the REPL, and is the reference the compiled side is checked against.
[ARCHITECTURE.md](docs/ARCHITECTURE.md) has the full picture.

## Repo layout

| Path | What is in it |
|---|---|
| `selfhost/` | The compiler to C, lexer, parser, checker, REPL and interpreter, written in Relic |
| `bootstrap/` | The compiler as committed C, so a clean checkout needs only a C compiler |
| `runtime/c/` | The C99 runtime compiled programs link against |
| `std/` | The standard library, written in Relic |
| `src/` | The optional C++17 host: lexer, parser, bytecode VM, tree-walker, built-ins |
| `examples/` | Small programs to read and run, plus standalone CLIs such as `tablecheck` |
| `tests/` | Golden programs, error cases, unit tests and consumer-project fixtures |
| `docs/` | The guide, language reference, standard library and internals |
| `cmake/` | `relic_add_program`, for building Relic programs from CMake |

## Build

Needs a C99 compiler (gcc, clang or MSVC) and CMake 3.16 or newer. No C++ compiler and nothing else. Supported on Linux and Windows.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

That builds the compiler from the committed C in `bootstrap/`, has it compile `selfhost/cgen.relic` from this checkout into `build/relicc`, and compiles and runs every golden program. To compile your own program:

```
./build/relicc hello.relic -o hello.c
cc -std=c99 -O2 -I runtime/c hello.c build/runtime/c/librelic_rt.a -lm -o hello
./hello
```

On Windows, link `build\runtime\c\Release\relic_rt.lib` and leave out `-lm`.

In a CMake project, add Relic (for example as a `relic/` submodule) and let `relic_add_program` do both steps:

```cmake
add_subdirectory(relic)
relic_add_program(hello src/hello.relic)   # makes the executable target hello
```

It works the same inside this repo (`examples/compiled/` is built that way) and needs only a C compiler. Details are in [CGEN.md](docs/CGEN.md#in-cmake).

A top-level build can also install Relic as a CMake package, for a project that does not carry the Relic source tree:

```
cmake --install build --prefix /opt/relic
```

```cmake
find_package(Relic 1.0 CONFIG REQUIRED)   # -DCMAKE_PREFIX_PATH=/opt/relic if needed
relic_add_program(hello src/hello.relic INSTALL)
```

The install holds `relicc`, the C runtime, `relic.h`, `std/` and the package files under `lib/cmake/Relic/`, and it keeps working after the prefix is moved. The `cmake_install_fixture` test proves it from a clean outside project on Linux and Windows.

For a practical standalone CLI, see [tablecheck](examples/tablecheck/README.md):
validate a CSV or TSV export, including quoted fields, check a unique key, and
summarize missing and distinct values. Its README has a one-command build and
a sample with the output from a real run.

### The C++ host

The host runs programs directly, has the REPL and the SDL2 graphics, and is the reference the compiled side is checked against. It needs a C++17 compiler:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DRELIC_BUILD_HOST=ON
cmake --build build
./build/relic hello.relic
```

Run `./build/relic` alone for the REPL. For graphics add `-DRELIC_SDL=ON` (needs SDL2; it turns the host on); see [examples/](examples/README.md). Compiled programs get the same `std/graphics` with `-DRELIC_C_SDL=ON` and `relic_add_program(name file GRAPHICS)`, which needs SDL2 but not the host ([C-RUNTIME.md](docs/C-RUNTIME.md#graphics)). The host build runs the host's own tests too and checks that the host and the compiled compiler write the same C.

## How the bootstrap works

The compiler is written in Relic, so building it from nothing needs a
starting point. That starting point is committed in `bootstrap/`:

1. `bootstrap/cgen.c` is the compiler, already turned into C by itself.
   A plain C compiler builds it as `relicc_stage0`.
2. `relicc_stage0` compiles `selfhost/cgen.relic` from this checkout,
   which produces the real `relicc`.
3. CI checks two things: that the committed bootstrap C is not stale,
   and that `relicc` compiling itself writes the same C again. That
   fixed point is what makes the self-hosting claim checkable instead
   of decorative.

If you change a file the bootstrap is made from, regenerate it with
`cmake -DBUILD=build -P tools/regen_bootstrap.cmake` and commit the
result; [CONTRIBUTING.md](CONTRIBUTING.md) lists which files count.

## Examples to try

After the build above, these run with no extra setup. The first three
are compiled programs; the word counter also runs on the C++ host.

| Example | Shows | Run |
|---|---|---|
| `examples/compiled/` | A Relic program built by CMake with `relic_add_program` | `./build/example_compiled one two` |
| `examples/tablecheck/` | A standalone CLI that validates CSV and TSV exports | See its [README](examples/tablecheck/README.md) |
| `examples/jsoncheck/` | A JSON validator from the C-only build | See its [README](examples/jsoncheck/README.md) |
| `examples/word_count.relic` | Counting words with `std/strings`, `std/lists` and `std/maps` | `./build/relic examples/word_count.relic README.md` (host build) |
| `examples/learn/` | 151 short programs meant to be read: algorithms, a text adventure, a todo list | See [EXAMPLES.md](docs/EXAMPLES.md) |

Graphics examples (`hello_window.relic`, `input_demo.relic`,
`mini_desktop/`) need an SDL2 build; [examples/README.md](examples/README.md)
has the commands.

## Format

`relic fmt` prints a file in canonical form. It needs the C++ host (`-DRELIC_BUILD_HOST=ON`). One file:

```
./build/relic fmt tests/fmt/in/readme_example.relic
```

That command's stdout:

```
# a messy program
let names = ["Ada", "Linus"]
fun greet(who) = print("hello {who}")
for name in names
    if (name == "Ada")
        greet(name)  # first
    else
        greet(name)
```

`--write` updates the file. `--check` prints nothing and exits 0 when every file is already formatted, and exits 1 when one would change. Details, including what is left alone, are in [FMT.md](docs/FMT.md).

## Relic in five minutes

```
# comments start with #
let count = 3              # declare with let
count = count + 1          # change it without let

let name = "Relic"
print("hello {name}")      # {} puts a value inside a string

# blocks are indented 4 spaces, no braces or colons
if count > 3 and name != ""
    print("big")
else if count == 3
    print("three")
else
    print("small")

let i = 0
while i < 3
    i = i + 1

for n in 1..4              # 1, 2, 3 (the end is left out)
    if n == 2
        next               # skip to the next turn
    print(n)

fun add(a, b)
    return a + b
fun double(x) = x * 2      # one-line form

let xs = [3, 1, 2]
append(xs, 4)
print(xs[0], len(xs))      # lists start at 0

let box = {title: "MONOLITH", version: 2}
box.version = 3
print(box.title, box["version"])
```

- Math: `+ - * / %`. `%` is the remainder: `10 % 3` is `1`.
- Numbers: `3` is an `int`, `3.5` and `1e3` are `float`. `/` always gives a float (`6 / 2` is `3.0`); `int(x)` cuts it back.
- Compare: `== != < <= > >=`. Logic: `and or not` (need real bools; stop early). Membership: `x in list`.
- Values: ints, floats, strings, `true`, `false`, `none`, lists and maps. Strings are UTF-8 and immutable: `len("héllo")` is `5`. Lists and maps are shared by reference; `==` compares them by value.
- Conditions must be `true` or `false`. `if 1` is an error. `if` always takes an indented block (no one-line `if`).
- A `fun` or `let` name exists only after that line has run. Put definitions above the top-level code that calls them (or call them from another function).
- Modules: `use lib/mathx` loads `lib/mathx.relic` next to your file; then call `mathx.square(3)`. Names starting with `_` stay private to their file.
- Standard library: `use std/strings`, then `strings.split("a,b", ",")`. Modules: strings, lists, maps, math, files, paths, json, csv, os, time, random, vfs, graphics, text, io, result ([STDLIB.md](docs/STDLIB.md)).
- Errors: `try` / `catch err` catches any runtime error (`err.message`); `fail("why")` raises one. `relic check FILE` finds mistakes without running.
- The sample above is checked by the `readme_sample` golden test.

More: the [guide](docs/GUIDE.md) walks through all of it, and the [reference](docs/LANGUAGE.md) has every rule.

## Standard library at a glance

Every module is written in Relic, in `std/`. Load one with `use`, then
call it by name: `use std/strings`, then `strings.split("a,b", ",")`.
[STDLIB.md](docs/STDLIB.md) documents each function, and
[docs/stdlib/](docs/stdlib/README.md) has one page per module with
examples the test suite runs.

| Module | For |
|---|---|
| `std/strings`, `std/text` | Splitting, joining, padding, case, searching, text layout |
| `std/lists`, `std/maps` | Map, filter, sort, group, take, keys, values, items |
| `std/math`, `std/random` | Math helpers and seeded random numbers |
| `std/files`, `std/paths`, `std/vfs` | Files on disk, path handling, an in-memory filesystem |
| `std/json`, `std/csv` | Parsing and writing JSON and CSV |
| `std/os`, `std/time`, `std/io` | Arguments, environment, clock and dates, input and output |
| `std/result` | Returning a value or an error without raising |
| `std/graphics` | SDL2 windows and drawing, in graphics builds |
| `std/udp` | Small datagrams between programs, with deadline and drain helpers, see [UDP.md](docs/UDP.md) |

## Design choices

A few choices shape the language. [DESIGN.md](docs/DESIGN.md) has the
full list and the reasons.

| Choice | Why |
|---|---|
| Indented blocks, no braces, semicolons or colons | Short lines that read top to bottom |
| Conditions must be real bools | `if 1` is almost always a mistake, so it is an error |
| `+` never mixes types | `"a" + 1` hides bugs; use `str(x)` or `{x}` |
| `/` always gives a float | No silent integer division |
| `let` declares, plain `=` changes | A typo in a name is an error, not a new variable |
| Maps keep insertion order | `keys`, `for` and printing are predictable |
| One file is one module, `_` names are private | No export lists to keep in sync |
| Reference counting plus a cycle collector | Freeing is immediate in the common case; cycles still get cleaned |

## Testing

```
ctest --test-dir build --output-on-failure
```

The default C-only build registers 1,000 tests. Most of them compile a
golden program from `tests/golden/` to C with `relicc`, build it with
the C compiler, run it and compare its output (or its error) with the
file next to it. The same programs also run on the C++ host in a host
build, and the two engines are compared against each other.

CI runs on Linux and Windows, plus an Alpine job with no C++ compiler
at all, so the claim that the default build needs only C is checked on
every push. [TESTING.md](docs/TESTING.md) explains each kind of test.

## Limits and non-goals

Honest edges, so nobody has to guess:

- Relic is built for one job: writing MONOLITH 2 and programs like it.
  It is not trying to replace a general-purpose language.
- There is no package manager and no third-party library ecosystem.
  Modules are files you keep next to your program, plus `std/`.
- Typing is dynamic. Optional `as` hints are checked at run time, not
  by a static checker.
- Graphics need SDL2 and an opt-in build flag. The default build has
  no window support, on purpose.
- Supported platforms are Linux and Windows. macOS is exercised by the
  SDL CI job, but it is not a promised target.
- Some things are deliberately out until Daniel picks them: time
  zones, Unicode-aware `upper` and `lower`, more than one graphics
  window, and a formal grammar. See the open questions in
  [DESIGN.md](docs/DESIGN.md#open-questions).

## Docs

Start at the [docs index](docs/README.md). The short list:

- [Guide](docs/GUIDE.md) and [language reference](docs/LANGUAGE.md)
- [Standard library](docs/STDLIB.md), one module at a time in [docs/stdlib/](docs/stdlib/README.md)
- [Command line and REPL](docs/CLI.md)
- [Formatter](docs/FMT.md)
- [Examples](docs/EXAMPLES.md) and the programs in [examples/](examples/README.md)
- [Architecture](docs/ARCHITECTURE.md), [compiler to C](docs/CGEN.md) and [C runtime](docs/C-RUNTIME.md)
- [Design choices](docs/DESIGN.md) and [testing](docs/TESTING.md)
- [Roadmap](docs/ROADMAP.md) and [changelog](CHANGELOG.md)

[M0N0LITH-2](https://github.com/DanielMellen-University/M0N0LITH-2) is written in Relic.

## Questions

**Do I need a C++ compiler?** No. The default build is C99 plus CMake.
The C++ host (`-DRELIC_BUILD_HOST=ON`) adds the REPL and a reference
interpreter, and is optional.

**Is the output a real program?** Yes. `relicc` writes C, your C
compiler builds it, and the result runs on its own. It links the small
runtime in `runtime/c/`, statically in the normal build.

**Why compile to C instead of machine code?** C compilers are
everywhere, including on Windows, and the generated C can be read when
something looks wrong. Native code generation is a stretch item on the
[roadmap](docs/ROADMAP.md), not a promise.

**Where do I start reading?** The [guide](docs/GUIDE.md) walks through
the language with runnable examples. The
[language reference](docs/LANGUAGE.md) has every rule, and
[ARCHITECTURE.md](docs/ARCHITECTURE.md) explains how the compiler and
host are put together.

**Can I use Relic in my own CMake project?** Yes, two ways: add this
repo with `add_subdirectory` and call `relic_add_program`, or install
Relic and use `find_package(Relic)`. Both are shown under
[Build](#build) and detailed in [CGEN.md](docs/CGEN.md#in-cmake).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). In short: run `ctest` before pushing, every bug fix adds a test, and new features need Daniel's approval first.

## License

MIT. See [LICENSE](LICENSE).
