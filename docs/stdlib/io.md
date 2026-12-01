# std/io

Small file helpers on top of `std/files`. Paths are relative to where the program runs, the same as `files`. `use std/io`.

## std/io


### is_file

`is_file(path)` is true when `path` is a file. A missing path and a folder are false.

### copy

`copy(from, to)` copies the text of one file onto another. `from` must be a file, not a folder. `to` is created or replaced.

### write_lines

`write_lines(path, lines)` writes each string as its own line, with a newline after every one, including the last. An empty list writes an empty file. A line that is not a string is an error.

### write_if_changed

`write_if_changed(path, text)` writes `text` to `path` when the file is missing or its contents differ. It returns true when a write happened, false when the file already held `text`. `path` and `text` must be strings.

Program: [write_if_changed.relic](../../examples/ref/io/write_if_changed.relic).

### append_lines

`append_lines(path, lines)` appends each string as its own line, with a newline after every one, including the last. An empty list is a no-op and does not create a file. `path` must be a string, and `lines` a list of strings.

Program: [append_lines.relic](../../examples/ref/io/append_lines.relic).
