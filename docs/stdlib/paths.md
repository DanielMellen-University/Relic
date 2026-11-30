# std/paths

Paths always use `/`. A backslash in the input is read as `/`. `use std/paths`. A path that is not a string fails with the function's name.

## std/paths

### Join and split

`join(a, b)` puts a slash between the parts. An absolute `b` replaces `a`. `base` is the last name. A path that ends in `/` has an empty base. `dir` is everything before that name. `ext` keeps the dot, and a leading dot belongs to the name, so `.hidden` has no extension. `stem` is the name without its last extension. A dotfile keeps its whole name.

`join("a", "b")` → `"a/b"`

`join("a/", "/b")` → `"/b"`

`join("a", "")` → `"a/"`

`base("a/b.txt")` → `"b.txt"`

`base("a/")` → `""`

`dir("a/b.txt")` → `"a"`

`dir("b.txt")` → `""`

`dir("/a/b")` → `"/a"`

`ext("a/b.txt")` → `".txt"`

`ext("a.tar.gz")` → `".gz"`

`ext(".hidden")` → `""`

`ext("Makefile")` → `""`

`stem("b.txt")` → `"b"`

`stem("a.tar.gz")` → `"a.tar"`

`stem(".bashrc")` → `".bashrc"`

### Normalize, parts, extension, relative

`normalize` collapses `.` and `..`. `parts` is those names. An absolute path starts with `"/"`. `.` has no parts. `is_abs` is whether the path starts with `/` or a backslash. `with_ext` swaps the extension. The new one is `""` or it starts with a dot and holds no slash. `relative(base, target)` is the path from the folder `base` to `target`. Both must be absolute, or both relative. The same folder is `"."`.

`normalize("a/./b/../c")` → `"a/c"`

`normalize("a\\b")` → `"a/b"`

`parts("a/./b/../c")` → `["a", "c"]`

`parts("/a/b")` → `["/", "a", "b"]`

`parts(".")` → `[]`

`is_abs("/a")` → `true`

`is_abs("a/b")` → `false`

`is_abs("")` → `false`

`with_ext("a/b.txt", ".md")` → `"a/b.md"`

`with_ext("a/b.txt", "")` → `"a/b"`

`with_ext(".hidden", ".txt")` → `".hidden.txt"`

`relative("/a/b", "/a/c/d")` → `"../c/d"`

`relative("/a/b", "/a/b")` → `"."`

`relative("a/b", "a/c")` → `"../c"`

### has_ext

`has_ext(p, e)` is whether `p` ends with the extension `e`. `e` may be `".txt"` or `"txt"`. `""` means `p` has no extension.

`has_ext("a/b.txt", ".txt")` → `true`

`has_ext("a/b.txt", "txt")` → `true`

`has_ext("Makefile", "")` → `true`

### with_stem

`with_stem(p, stem)` replaces the file name and keeps the directory and the extension. `stem` must not hold a slash. A dotfile has no extension, so the whole name is replaced.

`with_stem("a/b.txt", "c")` → `"a/c.txt"`

`with_stem("/b.txt", "c")` → `"/c.txt"`

`with_stem("a/.bashrc", "c")` → `"a/c"`

### join_all

`join_all(parts)` joins every part, left to right, with the same rule as `join`: an absolute part replaces what came before it. An empty list is `""`.

`join_all(["a", "b", "c"])` → `"a/b/c"`

`join_all(["a", "/b", "c"])` → `"/b/c"`

`join_all([])` → `""`

### split_ext

`split_ext(p)` returns `[p without its extension, the extension]`. The extension keeps the dot, or is `""` when there is none. A dotfile stays in one piece.

`split_ext("a/b.tar.gz")` → `["a/b.tar", ".gz"]`

`split_ext(".bashrc")` → `[".bashrc", ""]`

### is_rel

`is_rel(p)` is true when the path is not absolute. An empty path is relative. A backslash is read as a slash, as with the other helpers.

`is_rel("a/b")` → `true`

`is_rel("/a/b")` → `false`

`is_rel("")` → `true`

Program: [is_rel.relic](../../examples/ref/paths/is_rel.relic).

### with_name

`with_name(p, name)` is `p` with its final component replaced by `name`. `name` must not contain `/` or a backslash.

`with_name("a/b/c.txt", "d.md")` → `"a/b/d.md"`

`with_name("c.txt", "d.md")` → `"d.md"`

Program: [with_name.relic](../../examples/ref/paths/with_name.relic).

### ensure_ext

`ensure_ext(p, e)` is `p` with the extension `e`, left as it is when it already has that extension. `e` must be `""` or start with a dot, the same rule as `with_ext`.

`ensure_ext("notes", ".txt")` → `"notes.txt"`

`ensure_ext("notes.txt", ".txt")` → `"notes.txt"`

`ensure_ext("notes.md", ".txt")` → `"notes.txt"`

Program: [ensure_ext.relic](../../examples/ref/paths/ensure_ext.relic).

### without_ext

`without_ext(p)` is `p` with its extension removed, the same result as `with_ext(p, "")`. A leading dot in the name stays, so `.bashrc` is unchanged.

`without_ext("a/b/c.txt")` → `"a/b/c"`

`without_ext("a/b.tar.gz")` → `"a/b.tar"`

Program: [without_ext.relic](../../examples/ref/paths/without_ext.relic).

### is_hidden

`is_hidden(p)` is true when the final component starts with a dot, except for `.` and `..` themselves.

`is_hidden(".bashrc")` → `true`

`is_hidden("a/.env")` → `true`

`is_hidden("a/b")` → `false`

`is_hidden(".")` → `false`

Program: [is_hidden.relic](../../examples/ref/paths/is_hidden.relic).

### depth

`depth(p)` is how many components remain after `normalize`. An empty path is 0, and a path that is only `/` is 0.

`depth("a/b/c")` → `3`

`depth("/a/b")` → `2`

`depth("a/./b/../c")` → `2`

Program: [depth.relic](../../examples/ref/paths/depth.relic).

### with_dir

`with_dir(p, d)` is the final component of `p` under folder `d`, the same as `join(d, base(p))`.

`with_dir("a/b.txt", "out")` → `"out/b.txt"`

Program: [with_dir.relic](../../examples/ref/paths/with_dir.relic).

### suffixes

`suffixes(p)` is every trailing extension of the final component of `p`, last one last, each including the dot. `a.tar.gz` is `[".tar", ".gz"]`. A name with no extension, or a dotfile such as `.bashrc`, is `[]`.

`suffixes("a.tar.gz")` → `[".tar", ".gz"]`

`suffixes(".bashrc")` → `[]`

Program: [suffixes.relic](../../examples/ref/paths/suffixes.relic).

### is_root

`is_root(p)` is true when `p` normalizes to `"/"`. An empty path is not the root.

`is_root("/")` → `true`

`is_root("/a/..")` → `true`

`is_root("")` → `false`

Program: [is_root.relic](../../examples/ref/paths/is_root.relic).

### common

`common(a, b)` is the longest shared prefix of `a` and `b` after normalize, as a path. If one is absolute and the other is not, the result is an empty string. Two absolute paths that share only the root give `"/"`.

`common("/a/b/c", "/a/b/d")` → `"/a/b"`

`common("a/b", "a/c")` → `"a"`

`common("/a", "/b")` → `"/"`

Program: [common.relic](../../examples/ref/paths/common.relic).

### ancestors

`ancestors(p)` is the parent folders of `p` after normalize, nearest first. An absolute path ends at `"/"`. A relative path ends at `"."`. `p` itself is not in the list. The root and `"."` give `[]`.

`ancestors("/a/b/c")` → `["/a/b", "/a", "/"]`

`ancestors("a")` → `["."]`

Program: [ancestors.relic](../../examples/ref/paths/ancestors.relic).

### equal

`equal(a, b)` is true when `a` and `b` are the same path after normalize. An empty path and `"."` are equal.

`equal("a/b/../c", "a/c")` → `true`

`equal("a", "/a")` → `false`

`equal("", ".")` → `true`

Program: [equal.relic](../../examples/ref/paths/equal.relic).
