# std/text

More text helpers on top of `std/strings`. Case that looks at words, splitting once, and indent. `use std/text`.

## std/text


### is_blank

`is_blank(s)` is true when `s` is empty or every character is space, tab, newline or CR.

`is_blank("  ")` → `true`

`is_blank("")` → `true`

`is_blank(" a")` → `false`

### partition

`partition(s, sep)` returns `[the text before sep, sep, the text after]` for the first `sep`. When `sep` is not there, the result is `[s, "", ""]`.

`partition("a=b=c", "=")` → `["a", "=", "b=c"]`

`partition("abc", "=")` → `["abc", "", ""]`

### replace_first

`replace_first(s, old, new)` replaces the first `old` with `new`. No match leaves `s` as it is. An empty `old` is an error.

`replace_first("aaa", "a", "b")` → `"baa"`

`replace_first("abc", "z", "q")` → `"abc"`

### title

`title(s)` gives each word an ASCII capital first letter and lower case for the rest. Spaces stay as they are, including runs of them.

`title("hELLO  world")` → `"Hello  World"`

`title("a")` → `"A"`

### indent

`indent(s, prefix)` puts `prefix` at the start of every line. A final newline is kept, and a blank line in the middle gets the prefix too. An empty text stays empty. `indent("a\nb\n", "  ")` is two lines, each starting with two spaces.

`indent("", ">")` → `""`

### normalize_newlines

`normalize_newlines(s)` is `s` with CR LF and bare CR turned into LF. LF already in `s` stays LF.

`normalize_newlines("ab")` → `"ab"`

`normalize_newlines("")` → `""`

Program: [normalize_newlines.relic](../../examples/ref/text/normalize_newlines.relic).

### Editor coordinates

Offsets, lines, and columns start at zero. Offsets count code points in the
original string. Columns count code points from the start of a line. A tab
or a combining mark takes one column. Offset `len(s)` is valid.

LF (`\n`), CRLF (`\u{d}\n`), and bare CR (`\u{d}`) each end a line.
CRLF counts as two code points in offsets. The offset before a newline gives
the column just after the line's content, and the offset after it gives
column zero of the next line. An offset between CR and LF is an error.
Empty text has one empty line. A final newline starts an empty last line.

If the text has `n` lines, the range `[first, last)` takes bounds from
`0` through `n`, with `first <= last`. Boundary `n` is the end of the
text. Equal bounds select an empty range. All coordinate and range arguments
must be non-negative ints. Out-of-bounds arguments are errors.

#### offset_to_position

`offset_to_position(s, offset)` returns `[line, column]`.

`offset_to_position("é\u{d}\n🙂", 3)` → `[1, 0]`

#### position_to_offset

`position_to_offset(s, line, column)` returns the original code-point
offset. A column can reach the end of its line's content.

`position_to_offset("é\u{d}\n🙂", 1, 1)` → `4`

#### line_range

`line_range(s, first, last)` returns the original text in the range,
including the newline sequence of each selected line that has one.

`line_range("one\ntwo", 1, 2)` → `"two"`

#### splice_lines

`splice_lines(s, first, last, replacement)` replaces the original text in
the range with the replacement string. It preserves the prefix and suffix
on either side. Supply any newlines that belong in the replacement.
An empty replacement deletes the range, and equal bounds insert text.

`splice_lines("one\ntwo", 0, 1, "")` → `"two"`

### paragraphs

`paragraphs(s)` is the list of paragraphs in `s`, split on one or more blank lines. Each paragraph keeps the newlines between its own lines. Leading and trailing blank lines are dropped. An empty text is `[]`.

`paragraphs("hello\n\nworld")` → `["hello", "world"]`

`paragraphs("")` → `[]`

Program: [paragraphs.relic](../../examples/ref/text/paragraphs.relic).

### unwrap_lines

`unwrap_lines(s)` joins the lines of each paragraph with a space, and keeps a blank line between paragraphs. A paragraph is a run of non-blank lines, the same split `paragraphs` uses.

`unwrap_lines("hello\nthere")` → `"hello there"`

`unwrap_lines("")` → `""`

Program: [unwrap_lines.relic](../../examples/ref/text/unwrap_lines.relic).

### strip_margin

`strip_margin(s)` takes a leading run of spaces or tabs and a following `|` off each line. A line with no `|` is left as it is. A final newline is kept.

`strip_margin("  |hello")` → `"hello"`

`strip_margin("")` → `""`

Program: [strip_margin.relic](../../examples/ref/text/strip_margin.relic).

### pad_lines

`pad_lines(s, prefix, suffix)` puts `prefix` at the start of every line and `suffix` at the end. `suffix` defaults to an empty string. A final newline is kept. An empty text stays empty.

`pad_lines("a", "> ", " <")` → `"> a <"`

`pad_lines("", "> ")` → `""`

Program: [pad_lines.relic](../../examples/ref/text/pad_lines.relic).

### truncate_words

`truncate_words(s, n)` is the first `n` words of `s`, joined by a single space. `n` must be an int, 0 or more. Words are those `strings.words` finds. `n` of 0 is an empty string. If `s` has `n` words or fewer, every word is kept.

`truncate_words("one two three four", 2)` → `"one two"`

`truncate_words("a b", 0)` → `""`

Program: [truncate_words.relic](../../examples/ref/text/truncate_words.relic).

### common_indent

`common_indent(s)` is the longest prefix of spaces or tabs that every non-blank line of `s` starts with. Blank lines are ignored. If `s` has no non-blank line, the result is an empty string.

`common_indent("  a\n  b\n    c")` → `"  "`

`common_indent("  a\nb")` → `""`

Program: [common_indent.relic](../../examples/ref/text/common_indent.relic).

### hanging_indent

`hanging_indent(s, first, rest)` puts `first` at the start of the first line and `rest` at the start of every later line. A final newline is kept. An empty text stays empty.

`hanging_indent("one", "- ", "  ")` → `"- one"`

`hanging_indent("", "> ", "  ")` → `""`

Program: [hanging_indent.relic](../../examples/ref/text/hanging_indent.relic).
