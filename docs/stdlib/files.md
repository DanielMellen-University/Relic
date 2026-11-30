# std/files

Text files and folders on the host disk. Paths are relative to where `relic` was started. `use std/files`.

Caught errors use the std name (`files.list(): cannot list x`), not the host name underneath.

These calls write in the current folder, so the checked examples are programs rather than one-line arrows. Each one runs in an empty directory.

## std/files

| Call | Returns | On failure | Program |
|---|---|---|---|
| `read(path)` | the whole text | `cannot open {path}`, also for a folder | [read.relic](../../examples/ref/files/read.relic) prints `true` when the text matches |
| `write(path, text)` | none | `cannot write {path}` | [write.relic](../../examples/ref/files/write.relic) writes `hello` and prints it back |
| `append_text(path, text)` | none | `cannot write {path}` | [append_text.relic](../../examples/ref/files/append_text.relic) prints `one` then `two` |
| `lines(path)` | list of strings | same as `read` | [lines.relic](../../examples/ref/files/lines.relic) prints `["one", "two"]`. A file that ends in a newline has no empty last line |
| `exists(path)` | bool | never fails. True for a file or a folder | [exists.relic](../../examples/ref/files/exists.relic) prints `true` then `false` |
| `is_dir(path)` | bool | never fails. False if missing | [is_dir.relic](../../examples/ref/files/is_dir.relic) prints `true`, `false`, `false` |
| `list(path)` | sorted names | `cannot list {path}` | [list.relic](../../examples/ref/files/list.relic) prints `["a.txt", "b.txt"]` |
| `make_dir(path)` | none | parents too. Fine if it already exists. `cannot make folder {path}` | [make_dir.relic](../../examples/ref/files/make_dir.relic) prints `true` |
| `remove(path)` | none | a file or an empty folder. Fails if missing or if the folder still has entries | [remove.relic](../../examples/ref/files/remove.relic) prints `false` |
| `remove_tree(path)` | none | folder and contents, or one file. A missing path is a no-op. A link is removed as the link | [remove_tree.relic](../../examples/ref/files/remove_tree.relic) prints `false` |
| `rename(from, to)` | none | `cannot rename {from}`. A folder is not renamed | [rename.relic](../../examples/ref/files/rename.relic) prints `hi` then `false` |
| `size(path)` | int, bytes | `cannot get the size of {path}`, also for a folder | [size.relic](../../examples/ref/files/size.relic) prints `2` |

`{path}` in the failure column is the path you passed, not a second argument.

### read_or

`read_or(path, fallback)` is the text of `path`, or `fallback` when the path is missing. `fallback` must be a string. A path that exists as a folder fails as `files.read` would.

`read_or("no-such-file-for-read-or.txt", "missing")` → `"missing"`

Program: [read_or.relic](../../examples/ref/files/read_or.relic).

### is_empty

`is_empty(path)` is true when `path` is a file with no bytes. A missing path or a folder fails, the same way `size()` does.

Program: [is_empty.relic](../../examples/ref/files/is_empty.relic).

### touch

`touch(path)` creates an empty file when `path` is missing. An existing file is left as it is, including its bytes. A folder at `path` is an error. Relic has no host call to update a file's modification time.

Program: [touch.relic](../../examples/ref/files/touch.relic).

### append_line

`append_line(path, line)` appends `line` and a newline to the file at `path`. A missing file is created. `line` must be a string.

Program: [append_line.relic](../../examples/ref/files/append_line.relic).

### list_files

`list_files(path)` is the names in the folder at `path` that are not folders, in the same order `list` gives. `path` must be a folder.

Program: [list_files.relic](../../examples/ref/files/list_files.relic).

### list_dirs

`list_dirs(path)` is the names in the folder at `path` that are folders, in the same order `list` gives. `path` must be a folder.

Program: [list_dirs.relic](../../examples/ref/files/list_dirs.relic).

### ensure_parent

`ensure_parent(path)` creates the folder that holds `path`, including any missing parents. A path with no folder part is a no-op.

Program: [ensure_parent.relic](../../examples/ref/files/ensure_parent.relic).

### clear

`clear(path)` replaces the file at `path` with no bytes. A missing path or a folder is an error.

Program: [clear.relic](../../examples/ref/files/clear.relic).
