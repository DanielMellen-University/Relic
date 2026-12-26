# Contributing to Relic

How work gets into this repo. Relic is the language only. Desktop and app work goes to [M0N0LITH-2](https://github.com/DanielMellen-University/M0N0LITH-2).

## Before you start

- New language features, std modules, built-ins and roadmap items need Daniel's approval first. Bug fixes, tests, docs, and finishing items already on the [roadmap](docs/ROADMAP.md) do not.
- Items marked **Default** in the docs can change. Items marked **Open** need a decision (see [DESIGN.md](docs/DESIGN.md#open-questions)).
- Read [ARCHITECTURE.md](docs/ARCHITECTURE.md) for where things live.

## Build and test

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DRELIC_BUILD_HOST=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Leave out `-DRELIC_BUILD_HOST=ON` to check the C-only build a fresh checkout gets (no C++ compiler needed). If you change a file `bootstrap/cgen.c` is made from (`selfhost/cgen.relic`, `lexer.relic`, `parser.relic`, `errfmt.relic`, `std/files.relic` or `std/strings.relic`), regenerate it with `cmake -DBUILD=build -P tools/regen_bootstrap.cmake` and commit it; `bootstrap_fresh` fails until you do. Other `selfhost/` and `std/` files do not need it. See [bootstrap/README.md](bootstrap/README.md).

For graphics work, also build with `-DRELIC_SDL=ON` into `build-sdl` and run its tests. Details: [TESTING.md](docs/TESTING.md).

## Rules for a change

- Every bug fix comes with a golden test that failed before the fix.
- Both engines must agree. `vm_matches_tree_walker` compares them on every golden program.
- The self-hosted side must keep up. A change to the lexer, parser or interpreter rules goes into `selfhost/` too, or `selfhost_lexer`, `selfhost_parser` and `selfhost_interp` fail.
- A new error message gets an error test (`.err`).
- Changing the README sample means changing `tests/golden/readme_sample.relic` to match.
- Docs change in the same commit as the behaviour they describe: [LANGUAGE.md](docs/LANGUAGE.md) for rules, [STDLIB.md](docs/STDLIB.md) for std, [CLI.md](docs/CLI.md) for the command line.

## Docs-only changes

- Run every command and example you add, on a clean checkout, and paste
  the real output. Do not write output from memory.
- Check every relative link you add or move, including anchors.
- Keep claims tied to the code: if the README says a module, test count
  or platform is supported, the repo should prove it.
- A screenshot or terminal recording must come from the real program.
  Say how it was recorded so it can be redone after a change.
- No hype words. Say what the thing does and what it does not do.

## Commits and versions

- Commit straight to `main` with normal commits. No force-push.
- One logical change per commit, with a message that says what changed.
- Run the tests before pushing, and check that CI is green on Linux and Windows after.
- The version lives in `project(relic VERSION ...)` in `CMakeLists.txt`. When it changes, also change it in:
  - the README status line;
  - [CLI.md](docs/CLI.md): the `relic --version` row and the REPL banner;
  - the first paragraph of [GUIDE.md](docs/GUIDE.md) and of [LANGUAGE.md](docs/LANGUAGE.md);
  - the `version_string()` row in [HOST.md](docs/HOST.md#embedding);
  - and add a [CHANGELOG](CHANGELOG.md) entry. Leave "since 1.0.x" notes alone: they say when something came in.

## Writing docs

- Plain, short sentences. Tables and lists over long paragraphs.
- Run every example you put in the docs and paste the real output.
- No em dashes.
