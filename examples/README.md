# Examples

Small programs that show the language at work. They are examples, not the MONOLITH 2 environment, which lives in [M0N0LITH-2](https://github.com/DanielMellen-University/M0N0LITH-2).

`compiled/` is built with no graphics and no host: `relic_add_program` in the top-level `CMakeLists.txt` compiles `compiled/main.relic` to C, so a normal build makes `build/example_compiled`. Try `./build/example_compiled one two`.

[`tablecheck/`](tablecheck/README.md) is a standalone CLI for validating CSV and
TSV exports, including RFC 4180 quoted fields, checking a unique key, and
reporting column completeness and distinct values. Its README has a one-command
build, realistic samples, and exact output/error/exit checks. A top-level
build includes it too.

[`jsoncheck/`](jsoncheck/README.md) validates JSON files from a C-only build.

[sourcecheck](sourcecheck/README.md) reports diagnostics from the self-hosted checker.

`word_count.relic` runs in any build: it counts the words in a file, or in a short text of its own, and prints the five most common, using `std/strings`, `std/lists` and `std/maps` (`words`, `group_by`, `map_values`, `sort_by`, `take`). Try `build/relic examples/word_count.relic README.md`.

The other three need a graphics build. Run the commands from the repo root unless the table says otherwise.

```
cmake -S . -B build-sdl -DRELIC_SDL=ON     # needs SDL2 (apt install libsdl2-dev, brew install sdl2)
cmake --build build-sdl
```

| Example | Shows | Run |
|---|---|---|
| `hello_window.relic` | opening a window, drawing shapes, a 2-second loop | `build-sdl/relic examples/hello_window.relic` |
| `input_demo.relic` | keyboard and mouse input, text, a BMP image (`sprite.bmp`) | `build-sdl/relic examples/input_demo.relic` (from the repo root; Escape quits) |
| [`mini_desktop/`](mini_desktop/README.md) | one program with modules as values, an event loop, focus, files and JSON settings | `cd examples/mini_desktop && ../../build-sdl/relic desktop.relic` |

- Add `SDL_VIDEODRIVER=dummy` in front to run with no visible window.
- In a build without SDL, each one prints a short message saying it needs a graphics build.
- For programs without graphics, see the [guide](../docs/GUIDE.md) and the golden tests in `tests/golden/`.
- [`learn/`](learn/README.md) holds 151 short programs meant to be read and run, each with its expected output next to it. `ref/` shows one standard-library call at a time. [docs/EXAMPLES.md](../docs/EXAMPLES.md) explains how both sets are tested.
- [`sourcecheck/`](sourcecheck/README.md) reports diagnostics from the self-hosted checker, and is built by the normal build.
