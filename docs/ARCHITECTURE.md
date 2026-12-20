# Architecture

How Relic is built today: the build (C only by default, see [Build targets](#build-targets)), the C++17 host, its two engines, memory, and the Relic-written copies in `selfhost/`. The C runtime for compiled Relic (`runtime/c/`) has its own page, [C-RUNTIME.md](C-RUNTIME.md). Everything here is **Default** unless marked **Open**. Built-ins and embedding are in [HOST.md](HOST.md).

## Folders

```
Relic/
  CMakeLists.txt
  cmake/            Relic.cmake: relic_add_program(name file)
  bootstrap/        cgen.c: cgen compiled to C by itself (generated, committed), see bootstrap/README.md
  src/
    main.cpp        C++ host (built with RELIC_BUILD_HOST=ON); command line: picks REPL, file runner or a debug dump
    core.*          Session (REPL and tree-walk runner), VM runner, dumps
    lexer/          source text to tokens, INDENT/DEDENT
    parser/         tokens to AST
    fmt/            `relic fmt`: canonical source, comments kept (see FMT.md)
    ast/            AST node types and the --ast dump
    interp/         values, tree-walk interpreter, modules, ops.hpp (shared operations), gc.cpp (cycle collector)
    vm/             bytecode compiler and stack VM (the default engine)
    builtins/       built-in functions; graphics.cpp holds the optional SDL2 ones (font8x12.inc is its generated font, shared with runtime/c/rl_gfx_sdl.c)
    diag/           error messages with file, line, column
  runtime/c/        C99 runtime for compiled Relic (C1), see C-RUNTIME.md
  std/              standard library, written in Relic
  selfhost/         lexer, parser, interpreter and C code generator written in Relic
  examples/         small language examples (see examples/README.md)
  bench/            benchmark programs for tools/bench.sh
  tests/
    golden/         .relic programs with expected output (helpers in modules/)
    sdl/            headless graphics tests, SDL builds only
    unit/           C++ tests
  tools/            golden and cgen runners, comparison scripts, bootstrap check and regen, bench.sh, gen_font.py
  docs/
```

## Build targets

The default build needs only a C compiler. The C++ host is built with `-DRELIC_BUILD_HOST=ON`.

| Target | Build | What it is |
|---|---|---|
| `relic_rt` | all | the C runtime library from `runtime/c/` (plain C99), with `relic_rt_tests` and `relic_rt_demo` |
| `relicc_stage0` | all | the compiler built from the committed `bootstrap/cgen.c` (stage 0) |
| `relicc` | all | `selfhost/cgen.relic` from this checkout compiled by `relicc_stage0` (stage 1, C in `build/bootstrap/stage1.c`): the compiler to C |
| `example_compiled` | all | `examples/compiled/main.relic` built with `relic_add_program` (`cmake/Relic.cmake`) |
| `cgen_<name>` | all | a golden compiled to C and linked with `relic_rt`, sources in `build/cgen/`. Written by `relicc`, or in a host build by cgen on the host, which also adds `cgen_selfhost_tokens`, `cgen_selfhost_ast` and `cgen_selfhost_cgen` |
| `relic_core` | host | static library: lexer, parser, AST, tree-walker, VM, built-ins |
| `relic` | host | the command line program, links `relic_core` |
| `relic_tests` | host | unit tests, links `relic_core` |

Options: `-DRELIC_BUILD_HOST=ON` adds the C++ host and its tests (off by default). `-DRELIC_C_RUNTIME=OFF` leaves out `runtime/c/` and everything compiled (only allowed with the host); `-DRELIC_CGEN_TESTS=OFF` leaves out only the `cgen_*` targets; it defaults to off when Relic is added to another project with `add_subdirectory`. `-DRELIC_SDL=ON` builds the SDL2 graphics built-ins into the host and turns the host on (off by default). `-DRELIC_C_SDL=ON` also builds `relic_rt_gfx`, the C runtime with the SDL2 module (`runtime/c/rl_gfx_sdl.c`) in place of the stub, for programs built with `relic_add_program(... GRAPHICS)`; it does not need the host (off by default). With either, SDL2_image (PNG, JPG) and SDL2_ttf (TrueType) are used when CMake finds them. `RELIC_STD_DIR` is set to the source tree's `std/` at build time; `$RELIC_STD` overrides it at run time. The version comes from `project(relic VERSION ...)` in `CMakeLists.txt` through `src/version.hpp.in`.

## Pipeline

```
source -> lexer -> tokens -> parser -> AST -> compiler -> bytecode -> VM   (default)
                                          \-> tree-walk interpreter         (--tree, REPL)
```

- **File runner:** `relic FILE` compiles the whole file and runs it on the VM. `relic --tree FILE` uses the tree-walker.
- **REPL:** runs each input on the tree-walker through the `Session` class (`src/core.cpp`), keeping globals alive between inputs.
- **Shared operations:** math, comparisons, indexing, fields, loops and built-in calls live in `src/interp/ops.hpp`, so both engines give the same results and errors.
- **Modules:** both engines load each file once, cache it by resolved path before running it (so cycles work), and read module names live.
- **Errors** from any stage go through `diag/` and name the file they happened in.
- **`relic check`** runs the lexer, the parser and the VM compiler's name resolution without running the program (`check_source` in `src/core.cpp`).

## Lexer

- Leading spaces become `INDENT` and `DEDENT` tokens, so the parser sees blocks as it would see braces.
- Inside `( )`, `[ ]` and `{ }` newlines are dropped.
- An interpolated string becomes `STRING_PART`, `INTERP_START`, the inner tokens, `INTERP_END`, and a final `STRING_END`. A plain string is one `STRING` token.

## Parser

- Recursive descent with the precedence table in [LANGUAGE.md](LANGUAGE.md#operators).
- `else if` chains are stored as an `If` inside the `else` slot.
- `return` is accepted anywhere by the parser; using it outside a function is a runtime error (and a `relic check` warning).
- Two caps, and they measure different things. Both are in this parser and in `selfhost/parser.relic`. Keep each pair equal. [LANGUAGE.md](LANGUAGE.md#limits) states them for users.
  - Parser nesting is 32 levels (100 before 1.0.16): blocks, brackets, and unary `-` and `not`. Each of those calls the parser again, so the cap stops a hostile file overflowing the C stack. The error is `too deeply nested (more than 32 levels)`. `relicc` runs this parser compiled to C and stops with the same error, before Windows' 1 MB stack runs out. A flat chain does not spend one of these 32 levels per link. `a + a + ...` and `else if` are loops.
  - Expression height is 10,000 (`kMaxDepth`). Each operator, call, index, field, unary, list, map and string with `{...}` is one level more than its deepest part, so `a + a + ...` with 10,000 `+` is legal and 10,001 is `expression is too deeply nested (limit 10000)`. An `else if` chain uses that same number for its links (`'else if' chain is too long (limit 10000)`), together with the links of any chain it sits in. This is not the 32-level stack cap. Before 1.0.36 there was no height cap, and about 55,000 links overflowed the host's C stack.

## Bytecode VM

The default engine since M10 (`src/vm/`). `relic --bytecode FILE` prints the compiled code.

- One flat instruction list per function. Jumps for `if`, `while`, `for`, `and`, `or`, `break` and `next`.
- Names resolve at compile time to a scope slot (hops up the chain, then slot). Top-level names are numbered globals; names found nowhere fall back to the built-ins.
- Only blocks that declare names get a scope at run time. Each `for` turn gets its own scope.
- Each file compiles to its own program with its own numbered globals. A module value reads its fields live from that file's globals.
- Each Relic call is one C++ call of the VM loop, so it is cheap on the host stack. The 800-call limit is the same as the tree-walker's.

- Late names: a nested function can read or set a name that its enclosing function declares further down. The compiler reserves two slots for it, the value and a mark (`LOAD_LATE` / `STORE_LATE`), and the `let` sets the mark (`MARK`). Until the mark is set, the access falls back to the next instruction, which reaches the outer name. This gives the same result as the tree-walker's run-time lookup (golden `vm_late_local`).
- Hints across functions: a name's `as` hint is known at compile time inside the function that declares it, since its `let`s run in order. A nested function can run after any of them, so it checks against the one hint all the name's declarations agree on. When they disagree, each `let` stores its hint in a hidden slot next to the name (`SET_HINT_GLOBAL` for a top-level name), and the nested function checks against that slot (`CHECK_HINT`, `CHECK_HINT_GLOBAL`). A store to a late name checks only once the `let` has run (`SKIP_UNLESS_LATE`). Same results as the tree-walker (golden `hint_relet`).

The only difference left between the engines is that the REPL uses the tree-walker.

### VM speed

`tools/bench.sh build/relic` on a Release build times both engines and checks they print the same. What makes the VM fast:

- `BINARY` carries its operator as a number. int and float math and compares skip the general path unless something unusual happens (overflow, division, mixed types).
- `for i in a..b` counts on the stack (`FOR_RANGE_PREP`, `FOR_RANGE_NEXT`) instead of building the list.
- A range start is checked (`RANGE_START`) before the end is evaluated, in `a..b` and in `for`, so a bad start stops the end from running, as in the tree-walker (1.0.17, golden `range_order`).
- Scopes that no closure kept, and value stacks, are reused instead of allocated per call or loop turn.

Fastest of 7 runs, Release, VM, before and after the speed pass (commit 76cfc43):

| bench | before | after |
|---|---|---|
| fib | 39 ms | 32 ms |
| lists | 50 ms | 41 ms |
| loops | 264 ms | 157 ms |
| strings | 46 ms | 32 ms |

## Values

`Map` is defined after `Value` in the host header because its hash table stores complete values. This also lets GCC 11 build the optional host.

One `Value` type: none, bool, int, float, string, list, map, function, built-in, module.

A `List` keeps its items in a vector that can start `head_` slots in: removing or inserting in the front half moves the items before the index instead of those after it, and the free slots are given back once they are over half (1.0.42). A `Map` (`src/interp/value.hpp`) is a hash table of the values and a list of the keys in insertion order. `remove` leaves a hole in that list, found through a key-to-position index the map builds at its first remove, and the list is compacted once holes are over half of it, so a remove is O(1) on average (1.0.41; before, it searched and shifted the whole list).

## Memory

- Lists, maps, functions and scopes are reference counted with the host's `std::shared_ptr`. Numbers are plain values. A string is a shared buffer (`Str` in `value.hpp`), never changed while shared: `x = x + t` (the VM marks the `+` of such an assignment with the place of `x`; the tree-walker sees the pattern) adds `t` to the end when only `x` and the value being computed hold it (`str_append_in_place`, 1.0.43). It also keeps its character count and, for long text past ASCII, the offset of every 64th character, once something asks for them (1.0.41; before, every read of a string variable copied it).
- Cycles: `src/interp/gc.cpp` keeps every list, map, function and scope on one list. A collection counts the references each one gets from other containers. If an object's total count is higher, something outside the heap (a C++ local, the VM stack, a module) holds it, so it is a root. Everything reachable from a root lives; the rest is cleared, and the reference counts free it.
- When: at calls and loop turns, once more than 100,000 containers exist and the count has doubled since the last collection, or when the program calls `gc()`. The same collector serves both engines.
- Cost: about 10 percent on `bench/`, from tracking each container.
- Deep nesting is freed with a work queue, not one C++ call per level.
- Still borrowed: the counts come from `std::shared_ptr`. The C runtime (`runtime/c/`) does its own counting and runs the same collector in plain C.

## Self-host

`selfhost/` holds the lexer, parser and interpreter again, written in Relic, plus the code generator that compiles Relic to C. They all run on the C++ host.

| File | What it is |
|---|---|
| `lexer.relic` | `lex(src)` gives `{tokens, err}`; stops at the first error |
| `tokens.relic` | `relic selfhost/tokens.relic FILE` prints the same dump as `--tokens`, with the same exit codes (1 for a lex error, 2 for no file or one that cannot be opened) |
| `tokens_fmt.relic` | string quoting shared by the dumps |
| `parser.relic` | `parse(tokens)` gives `{tree, err}`; nodes are maps `{kind, text, line, col, kids}` |
| `ast.relic` | `relic selfhost/ast.relic FILE` prints the same tree as `--ast`, with the same exit codes |
| `interp.relic` | tree-walk interpreter with every built-in, `try` / `catch`, `as` hints, int and float, UTF-8, `use` (own files and `std/`) |
| `errfmt.relic` | prints errors the way the host does |
| `run.relic` | `relic selfhost/run.relic FILE` runs a program like `relic FILE`, with the host's exit codes (1 for an uncaught error, 2 for no file or one that cannot be opened) |
| `check.relic` | `relic selfhost/check.relic FILE...` prints what `relic check FILE...` prints and exits with the same code (SH4, since 1.0.27) |
| `repl.relic` | `relic selfhost/repl.relic` is the host's REPL written in Relic: same values, errors, blocks and exit code on every REPL script (SH4, since 1.0.31) |
| `cgen.relic` | `relic selfhost/cgen.relic FILE -o OUT.c` writes C99 for the C runtime, with every module the program uses; see [CGEN.md](CGEN.md) |

How the interpreter works:

- After the first error, every step sees an `ERR` token (parser) or a stored `rt.err` (interpreter), so the work winds down without checks at each call.
- Functions and modules are maps tagged with the key `chr(1)`, which Relic source cannot write by accident. Modules are cached by normalized path.
- Number math and `int()` / `float()` run on the host inside a `try`, so an int overflow becomes the program's own error.
- `host_*` built-ins are reached through `host_call`, which is how `use std/...` works.

What works:

- `relic selfhost/run.relic FILE args...` passes the args to the program (`selfhost_args`).
- It can run itself: `relic selfhost/run.relic selfhost/run.relic FILE` works (`selfhost_nested`, about 1 s). To make that possible, tagged maps also carry a list under `chr(2)` that is checked by identity (`host_same`), so the inner copy's functions look like plain maps to the outer copy.
- A program can run another inside itself, with its output captured, a step limit, refused built-ins, its own module loader and input fed line by line. See [Running a program inside another](#running-a-program-inside-another).
- `num()` hands the string to the host's `num()`, so the answers and errors are the same (golden `num_edges`).
- `eval` runs on an explicit frame stack (SH3, option C, 1.0.14 onward): leaves are answered at once, any other node gets a small list frame `[step, node, env]` with a whole-number step code. Since 1.0.15 every expression kind runs on the stack except calls, and since 1.0.19 statements run on a frame stack too (blocks, `if`, `while`, `for`, `try`). Since 1.0.21 `run` drives one stack, `machine`, for statements, expressions and calls: a call pushes a `k_call` frame (arity and `as` checks first, then `rt.file` switched to the function's file) with the body on top, and a `use` of a new module pushes a `k_module` frame with the module's body on top. `return` unwinds to the nearest `k_call`, `break` and `next` to the nearest loop (not past a function or module), and an error to the nearest `try` frame, leaving each call on the way like the host does (std boundary, depth, file). So a Relic call costs no host call. The old recursive `eval`, `exec_body` and `call` were deleted in 1.0.22 (slice 6), so nothing in the file recurses on the host for a Relic call, a block or an expression.
- `check.relic` (SH4) walks the tree the way the host's VM compiler does (`vm_check` in `src/vm/vm.cpp`), with the same scopes: a function scope holds its parameters and the names of its body, a block gets a scope only if it has its own `let` or `fun`, and a name a block declares further down is pending, so a function nested in that block may read it. A read found nowhere is "not defined" with the same "did you mean" hint (`interp.suggest`, for the first 50 in line order as in the host), unless a top-level `let`, `fun` or `use` anywhere in the file declares it; a read in the main code of a top-level name before its line is "used before it is defined". `return` outside a function, `break` and `next` outside a loop, and number literals that do not fit come out too. `selfhost_check` compares it with `relic check` on 15 hand-written cases (`tests/check_cases`) and on every `.relic` file in the tree, and the same compiled to C (`cgen_selfhost_check`) and on the Relic-written interpreter (`selfhost_check_nested`) give the same warnings. `tools/fuzz_check.py` makes random programs for a bigger comparison by hand.
- Float literals too small for a normal float round to a subnormal or `0.0`, as the host's `strtod` does. Since 1.0.36 `num()` does the same, so `interp.relic` and `check.relic` read every literal with `num()`, and `cgen.relic` writes a tiny one as a whole number of steps of 2^-1074 (a C compiler warns about a literal it truncates to zero). From 1.0.34 to 1.0.35 `floatlit.relic` worked the float out from the digits, because `num()` refused these (golden `float_tiny`).
- Long chains (`a + b + ...`, `f()()...`, `m.a.a...`, `else if ...`) run in all of the tools up to the expression-height cap of 10,000 (the Parser section above; not the 32-level nesting cap). `parser.relic` counts it like the host's parser (1.0.36, test `depth_limit`): `run.relic` keeps them on its frame stack, and since 1.0.33 the parser reads `else if` with a loop and `ast.relic` and `check.relic` walk expressions from a list instead of recursing. Before, about 770 to 790 links in a row stopped them with `too much recursion` while the host went on.
- `repl.relic` (SH4, since 1.0.31) is the loop of `repl` in `src/core.cpp` over `os.prompt`: the same rules for what opens a block (the first word, or a `fun` header without `=`, also after a header spread over lines), when a bracket is still open, the blank line that ends a block, `:quit`, and a block cut off by the end of the input. One interpreter runtime (`new_runtime`, `set_main` with `<repl>`) lives for the whole session, so names stay. To print a bare expression it turns the input's last `ExprStmt` into a `let` of a name nobody can type, reads the value back and removes it, so the value is printed with `interp.repr` like the host's `repr`. An error is reset after it is printed (`rt.err = none`); `errfmt.show("<repl>", err)` prints no source line because there is no file. It reads input through `os.prompt`, so the banner and the prompts appear only on a terminal.
- `==` on lists and maps and printing them run on their own stacks since 1.0.29, like the host (`==` gives up past 10000 levels, printing shows `[...]` past 1000), so a list nested 1100 deep compares and prints; before, both recursed on the host and stopped with `too much recursion` at about 800 levels (golden `deep_values`).
- `gc()` runs the host's collector, since the interpreter's values live on the host heap. The count includes the interpreter's own containers, but `gc_cycles` gives the same output (1.0.13).

Limits today:

- Recursion reaches the host's limit since 1.0.21: `too much recursion (more than 800 calls deep)` at the same call, catchable, like the host (`rt_recursion`, `try_recursion` and `c_demo` are compared now). Before, every Relic call cost several host calls, and recursion stopped at about 262 levels for a block body and 395 for an expression body, with an error the program could not catch. A third nested level of `run.relic` works now too (about 67 s for `hello`).
- No VM. `check` is `selfhost/check.relic` and the REPL is `selfhost/repl.relic`, run by hand: `relic check` and the `relic` REPL are still the host's.
- It is slow: `bench/fib.relic` takes about 9 s on it against about 35 ms on the host VM (Release).

What still comes from the C++ host: running all of it, reference counting and the cycle collector, number parsing, files, clocks, float math, process access and graphics (`host_*`), and the command line.

### Running a program inside another

M0N0LITH-2's IDE runs the program being edited in `selfhost/interp.relic`, inside the desktop. A runtime from `interp.new_runtime()` has these fields for that, all off by default, so a program run the usual way sees no difference:

| Field | Default | Set it to |
|---|---|---|
| `rt.out` | `none` | a list: `print` and `eprint` add their lines to it instead of writing them (1.0.44) |
| `rt.steps` | `-1` (no limit) | a number of machine steps; at 0 the run stops with `stopped: the program ran too long`, which no `try` catches, and `rt.stopped` is `true` (1.0.44) |
| `rt.denied` | `{}` | a map of `host_*` names; calling one fails with `NAME(): not available here` (1.0.44). The `std/` wrappers report it under their own name, as `os.exit(): not available here` |
| `rt.load` | `none` | a function from a file path to its text, or `none` for no such file; every `use` other than `std/` reads its module through it, not from disk (1.0.45) |
| `rt.cancelled` | `false` | read it after a run: `true` when the host cancelled the run with `interp.cancel(rt)`. A run paused for input is discarded at once; a cancel asked for before or during a run, for example from `rt.load`, stops it at the next machine step. No `try` catches it, and a later `resume` does nothing |
| `rt.input` | `none` | a list of lines: `host_read_line` (so `os.read_line` and `os.prompt`) takes the first, and adds prompt and line to `rt.out` when that is set. When the list is empty, `interp.run` returns with the call still to do and `rt.waiting` set to its prompt; `interp.resume(rt, line)` goes on from there. Steps keep counting across a pause (1.0.45) |

Run from the repo root, this prints `name? ` and then `["name? Ada", "hi Ada"] none none`:

```
use selfhost/lexer
use selfhost/parser
use selfhost/interp

let files = {"/w/greet.relic": "fun hi(n) = \"hi \" + n\n"}
fun load(path)
    if path in files
        return files[path]
    return none

let src = "use std/os\nuse greet\nlet n = os.prompt(\"name? \")\nprint(greet.hi(n))\n"
let rt = interp.new_runtime()
rt.out = []                    # print and eprint add lines here
rt.steps = 100000              # then stop, even inside try
rt.denied = {host_exit: true}  # host_exit(): not available here
rt.load = load                 # `use greet` reads /w/greet.relic from the map
rt.input = []                  # read_line takes lines from here, or pauses
interp.set_main(rt, "/w/main.relic")
interp.run(rt, parser.parse(lexer.lex(src).tokens).tree)
print(rt.waiting)              # the prompt it waits at
interp.resume(rt, "Ada")
print(rt.out, rt.err, rt.waiting)
```

`interp.outcome(rt)` names the state a returned run is in, so the host can
tell the five apart without reading the fields: `"done"`, `"waiting"` at an
input pause, `"cancelled"`, `"stopped"` at the step limit, or `"error"` for a
runtime error in `rt.err`. `interp.cancel(rt)` gives `true` when the cancel
was accepted and `false` when the run is already cancelled or has already
ended in an error or the step limit.

`selfhost_hooks` (`tests/selfhost/hooks.relic`) tests each field.

## Where this is going

Daniel picked the bootstrap: a Relic compiler written in Relic that emits C, built by a normal C compiler. Milestones C1 to C5 are in [PROJECT_PLAN.md](PROJECT_PLAN.md#self-host-and-bootstrap), and all five are done. C1 is the C runtime ([C-RUNTIME.md](C-RUNTIME.md)). C2 and C3 are the code generator for the whole language, and in C4 it compiled itself to the same C it was compiled from ([CGEN.md](CGEN.md)). In C5 that C was committed as `bootstrap/cgen.c` and the C++ host left the default build: a fresh checkout builds with only a C compiler, and the host is an optional cross-check ([CGEN.md](CGEN.md#bootstrap)). The Relic-written interpreter above stays as a testing aid.
