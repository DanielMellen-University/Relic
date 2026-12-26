# Demo recording

`demo.svg` in this folder is the terminal recording shown in the
[README](../README.md#demo). It is not a mock-up: every line of output
came from running the commands below in a clean checkout, after the
default C-only build:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Transcript

```
$ cat hello.relic
fun greet(who)
    print("hello {who}")

for name in ["Ada", "Linus", "Grace"]
    greet(name)
$ ./build/relicc hello.relic -o hello.c
$ cc -std=c99 -O2 -I runtime/c hello.c build/runtime/c/librelic_rt.a -lm -o hello
$ ./hello
hello Ada
hello Linus
hello Grace
# the same path for a standard-library program:
$ ./build/relicc examples/word_count.relic -o word_count.c
$ cc -std=c99 -O2 -I runtime/c word_count.c build/runtime/c/librelic_rt.a -lm -o word_count
$ ./word_count examples/word_count.relic
163 words, 104 different
  12  =
   7  the
   6  in
   6  let
   5  #
```

## How it was made

The commands were run for real and their output captured to a text
transcript. The SVG is that transcript rendered as a dark terminal
window, one text line per transcript line, so it stays sharp at any
size and the text can be checked against a fresh run.

To redo it after a change: rebuild, run the transcript commands again,
compare the output, and re-render the SVG from the new transcript. If
the output differs, the recording is stale and should be replaced, not
edited by hand.
