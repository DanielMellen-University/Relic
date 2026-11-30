# std/strings

Search, split, case and padding. `use std/strings`, then `strings.find(...)`.

## std/strings

A string argument that is not a string fails with the function's name, as in `strings.upper(): argument must be a string, got int`.

### find, contains, count, find_last, find_all, char_counts

`find(s, sub)` is the index of the first match, or `-1`. An empty `sub` is at `0`. Two lists find a run of items.

`find("hello", "ll")` → `2`

`find("hello", "z")` → `-1`

`find([1, 2, 3], [2])` → `1`

`contains(s, sub)` is `find(s, sub) >= 0`.

`contains("hello", "ell")` → `true`

`contains("hello", "xyz")` → `false`

`count(s, sub)` counts non-overlapping matches from the left. An empty `sub` is an error.

`count("aaa", "aa")` → `1`

`count("hello", "l")` → `2`

`find_last(s, sub)` is where the last match starts, and overlaps count.

`find_last("aaa", "aa")` → `1`

`find_last("hello", "z")` → `-1`

`find_all(s, sub)` gives where each `sub` starts, left to right. Matches do not overlap, as with `count` and `replace`.

`find_all("a.b.c", ".")` → `[1, 3]`

`find_all("aaaa", "aa")` → `[0, 2]`

`char_counts` gives a map from each character to how many times it appears, in the order each first appears.

`char_counts("hello")` → `{h: 1, e: 1, l: 2, o: 1}`

Programs: [find.relic](../../examples/ref/strings/find.relic), [contains.relic](../../examples/ref/strings/contains.relic), [count.relic](../../examples/ref/strings/count.relic), [find_last.relic](../../examples/ref/strings/find_last.relic), [find_all.relic](../../examples/ref/strings/find_all.relic), [char_counts.relic](../../examples/ref/strings/char_counts.relic).

### starts_with, ends_with, starts_with_any, ends_with_any

Both take two strings, or two lists.

`starts_with("hello", "he")` → `true`

`starts_with("hello", "lo")` → `false`

`starts_with([1, 2, 3], [1, 2])` → `true`

`ends_with("hello", "lo")` → `true`

`ends_with([1, 2, 3], [2, 3])` → `true`

`starts_with_any(s, parts)` and `ends_with_any(s, parts)` check a list of texts at once.

`starts_with_any("https://x", ["http://", "https://"])` → `true`

`ends_with_any("photo.png", [".jpg", ".gif"])` → `false`

Program: [starts_with_any.relic](../../examples/ref/strings/starts_with_any.relic).

### upper, lower, capitalize, swapcase, title, slug, camel_case, snake_case, kebab_case, rot13, initials

ASCII letters only. Other characters stay as they are. `capitalize` changes the first character and leaves the rest.

`upper("Hello")` → `"HELLO"`

`lower("Hello")` → `"hello"`

`capitalize("hello")` → `"Hello"`

`capitalize("relic lang")` → `"Relic lang"`

`swapcase` flips ASCII upper case to lower and lower to upper.

`swapcase("Relic 2!")` → `"rELIC 2!"`

`title` puts the first letter of each word in upper case and the rest in lower case. A word starts at a letter that does not follow a letter, a digit or a character past ASCII.

`title("hello world")` → `"Hello World"`

`title("o'neil 2nd")` → `"O'Neil 2nd"`

Program: [title.relic](../../examples/ref/strings/title.relic).

`slug` lowers the text and keeps ASCII letters and digits; each other run of characters becomes one `-`, with none at either end.

`slug("Hello, World!")` → `"hello-world"`

`slug("  Relic 1.0  ")` → `"relic-1-0"`

Program: [slug.relic](../../examples/ref/strings/slug.relic).

`camel_case` joins the words of an identifier as camelCase. Words are runs of ASCII letters and digits; a capital after a lower-case letter or digit starts a new word, and so does the last capital of a run that a lower-case letter follows.

`camel_case("user id-number")` → `"userIdNumber"`

`camel_case("parseHTTPRequest_v2")` → `"parseHttpRequestV2"`

Program: [camel_case.relic](../../examples/ref/strings/camel_case.relic).

`snake_case` finds the words the way `camel_case` does and joins them in lower case with `_`.

`snake_case("userIdNumber")` → `"user_id_number"`

`snake_case("getURL")` → `"get_url"`

Program: [snake_case.relic](../../examples/ref/strings/snake_case.relic).

`kebab_case` is the same as `snake_case` with `-` between the words.

`kebab_case("Max Width")` → `"max-width"`

`kebab_case("backgroundColor")` → `"background-color"`

Program: [kebab_case.relic](../../examples/ref/strings/kebab_case.relic).

`rot13` moves each ASCII letter 13 places along the alphabet and keeps its case. Doing it twice gives the text back.

`rot13("Hello, World!")` → `"Uryyb, Jbeyq!"`

Program: [rot13.relic](../../examples/ref/strings/rot13.relic).

`initials` gives the first character of each word, as `words` splits them, in upper case (ASCII letters only, like `upper`).

`initials("portable network graphics")` → `"PNG"`

Program: [initials.relic](../../examples/ref/strings/initials.relic).

### trim, trim_start, trim_end, trim_chars, squeeze

Space, tab, newline and carriage return. `trim` looks at both ends. The other two look at one end.

`trim("  hi  ")` → `"hi"`

`trim_start("  hi  ")` → `"hi  "`

`trim_end("  hi  ")` → `"  hi"`

`trim_chars` removes any character in `chars` from both ends.

`trim_chars("..hi..", ".")` → `"hi"`

`trim_chars("/a/b/", "/")` → `"a/b"`

`squeeze(s, c)` cuts each run of the one character `c` down to a single copy.

`squeeze("a  b   c", " ")` → `"a b c"`

`squeeze("mississippi", "s")` → `"misisippi"`

Program: [squeeze.relic](../../examples/ref/strings/squeeze.relic).

### Tests on characters

`is_digits` needs at least one character, each `0` to `9`. No sign and no point.

`is_digits("2048")` → `true`

`is_digits("")` → `false`

`is_digits("-3")` → `false`

`is_alpha` is the same idea for ASCII letters.

`is_alpha("Relic")` → `true`

`is_alpha("R2")` → `false`

`is_alnum` is true for ASCII letters and digits.

`is_alnum("Relic2")` → `true`

`is_alnum("R-2")` → `false`

`is_alnum("")` → `false`

`is_upper` is true when there is at least one ASCII letter and none are lower case. Digits do not count against it. `is_lower` is the other way round.

`is_upper("A1")` → `true`

`is_upper("Relic")` → `false`

`is_upper("1")` → `false`

`is_lower("a1")` → `true`

`is_space` is one character: space, tab, newline or carriage return.

`is_space(" ")` → `true`

`is_space("a")` → `false`

`is_blank` gives `true` for empty text, or text that holds only spaces, tabs, line feeds and carriage returns.

`is_blank("")` → `true`

`is_blank(" \t\n")` → `true`

`is_blank(" x ")` → `false`

Program: [is_blank.relic](../../examples/ref/strings/is_blank.relic).

`is_ascii` gives `true` when every character has a code point below 128. Empty text counts.

`is_ascii("hello")` → `true`

`is_ascii("café")` → `false`

Program: [is_ascii.relic](../../examples/ref/strings/is_ascii.relic).

`is_int` allows one `+` or `-` in front of the digits, the way `int` reads a whole number. No spaces and no point.

`is_int("-7")` → `true`

`is_int("4.2")` → `false`

Program: [is_int.relic](../../examples/ref/strings/is_int.relic).

`is_hex` needs at least one character, each `0` to `9` or `a` to `f` in either case. No `0x` in front.

`is_hex("ff00AA")` → `true`

`is_hex("0x1")` → `false`

Program: [is_hex.relic](../../examples/ref/strings/is_hex.relic).

### reverse, remove_prefix, remove_suffix, ensure_prefix, ensure_suffix, reverse_words

`reverse` flips code points, so a character past ASCII stays one character.

`reverse("relic")` → `"ciler"`

`reverse("ab")` → `"ba"`

`remove_prefix` and `remove_suffix` drop the part once when it is there, and return the text unchanged when it is not.

`remove_prefix("unhappy", "un")` → `"happy"`

`remove_prefix("happy", "un")` → `"happy"`

`remove_suffix("file.txt", ".txt")` → `"file"`

`remove_suffix("file.txt", ".md")` → `"file.txt"`

`ensure_prefix(s, pre)` puts `pre` in front unless `s` already starts with it. `ensure_suffix` does the same at the end.

`ensure_prefix("usr/bin", "/")` → `"/usr/bin"`

`ensure_suffix("notes", ".txt")` → `"notes.txt"`

`ensure_suffix("notes.txt", ".txt")` → `"notes.txt"`

Program: [ensure_prefix.relic](../../examples/ref/strings/ensure_prefix.relic).

`reverse_words` puts the words of `s`, as `words` splits them, in the other order with single spaces between.

`reverse_words("one two  three")` → `"three two one"`

Program: [reverse_words.relic](../../examples/ref/strings/reverse_words.relic).

### words, split, partition, rpartition, lines, join, replace, repeat, wrap, chunk, replace_last, between, splitn

`words` splits on runs of space and never returns an empty piece.

`words("  a  b ")` → `["a", "b"]`

`split` keeps empty pieces. An empty separator splits into characters.

`split("a,,b", ",")` → `["a", "", "b"]`

`split("ab", "")` → `["a", "b"]`

`partition` splits around the first match of `sep` into `[before, sep, after]`, or `[s, "", ""]` when `sep` is not there. `rpartition` splits around the last match, or returns `["", "", s]`. An empty `sep` is an error.

`partition("a=b=c", "=")` → `["a", "=", "b=c"]`

`partition("abc", "=")` → `["abc", "", ""]`

`rpartition("a=b=c", "=")` → `["a=b", "=", "c"]`

`rpartition("abc", "=")` → `["", "", "abc"]`

`lines` splits on newlines, drops a carriage return before a newline, and drops an empty last line when the text ends with a newline.

`lines("one\ntwo\n")` → `["one", "two"]`

`join` turns each item into text with `str` and puts the separator between them.

`join(["a", "b", "c"], ", ")` → `"a, b, c"`

`join([1, 2, 3], "-")` → `"1-2-3"`

`replace` swaps every non-overlapping match from the left.

`replace("aaa", "aa", "b")` → `"ba"`

`repeat` copies the text. A count of 0 or less gives `""`.

`repeat("ab", 3)` → `"ababab"`

`repeat("ab", 0)` → `""`

`wrap(s, width)` lays the words of `s` out in lines of at most `width` characters and gives the lines as a list. A word longer than `width` gets a line of its own.

`wrap("the quick brown fox", 10)` → `["the quick", "brown fox"]`

`wrap("", 5)` → `[]`

Program: [wrap.relic](../../examples/ref/strings/wrap.relic).

`chunk(s, n)` cuts `s` into pieces of `n` characters. The last piece holds what is left.

`chunk("abcdefg", 3)` → `["abc", "def", "g"]`

`chunk("", 2)` → `[]`

Program: [chunk.relic](../../examples/ref/strings/chunk.relic).

`replace_last(s, old, new)` changes only the last `old`.

`replace_last("a.b.c", ".", "/")` → `"a.b/c"`

`replace_last("abc", "x", "y")` → `"abc"`

Program: [replace_last.relic](../../examples/ref/strings/replace_last.relic).

`between(s, open, close)` gives the text after the first `open` and before the next `close` after it, or `none` when either is missing.

`between("f(x, y)", "(", ")")` → `"x, y"`

`between("no brackets", "(", ")")` → `none`

Program: [between.relic](../../examples/ref/strings/between.relic).

`splitn(s, sep, n)` splits at only the first `n` copies of `sep`, so there are at most `n + 1` pieces and the last keeps any later `sep`.

`splitn("k=v=w", "=", 1)` → `["k", "v=w"]`

`splitn("a,b,c", ",", 0)` → `["a,b,c"]`

Program: [splitn.relic](../../examples/ref/strings/splitn.relic).

### pad_left, pad_right, center, truncate, indent, dedent, zfill, expand_tabs, mask, insert_at

`pad_left` and `pad_right` add copies of `fill` until the text is at least `width` long. `center` puts the spare copy on the right. `truncate` cuts to `width` and ends a cut string with `tail`.

`pad_left("42", 5, "0")` → `"00042"`

`pad_right("go", 5, ".")` → `"go..."`

`center("hi", 6, ".")` → `"..hi.."`

`center("odd", 6, ".")` → `".odd.."`

`truncate("abcdef", 4, "...")` → `"a..."`

`truncate("abcdef", 2, "...")` → `".."`

`truncate("hi", 4, "...")` → `"hi"`

`indent` adds `prefix` to every non-blank line and leaves blank lines as they are. `dedent` removes common leading spaces or tabs from every non-blank line.

`indent("hi", "  ")` → `"  hi"`

`indent("", "  ")` → `""`

`dedent("  hi")` → `"hi"`

`zfill` pads with zeros on the left, after a leading `+` or `-`.

`zfill("42", 5)` → `"00042"`

`zfill("-42", 5)` → `"-0042"`

`zfill("12345", 3)` → `"12345"`

Program: [zfill.relic](../../examples/ref/strings/zfill.relic).

`expand_tabs(s, size)` turns each tab into the spaces that reach the next stop, one every `size` columns. Columns count again from 0 after a line feed.

`expand_tabs("a\tb", 4)` → `"a   b"`

`expand_tabs("abcd\te", 4)` → `"abcd    e"`

Program: [expand_tabs.relic](../../examples/ref/strings/expand_tabs.relic).

`mask(s, keep, c)` replaces every character but the last `keep` with the one character `c`.

`mask("4111222233334444", 4, "*")` → `"************4444"`

`mask("ab", 5, "#")` → `"ab"`

Program: [mask.relic](../../examples/ref/strings/mask.relic).

`insert_at(s, i, part)` puts `part` in before character `i`. `i` runs from `0` to `len(s)`.

`insert_at("helo", 3, "l")` → `"hello"`

Program: [insert_at.relic](../../examples/ref/strings/insert_at.relic).

### common_prefix, common_suffix

`common_prefix` gives the longest text that every string in the list starts with, and `common_suffix` does the same at the end. An empty list gives `""`.

`common_prefix(["flower", "flow", "flight"])` → `"fl"`

`common_prefix(["a", "b"])` → `""`

`common_suffix(["running", "jumping", "sing"])` → `"ing"`

`common_suffix([])` → `""`

Program: [common_prefix.relic](../../examples/ref/strings/common_prefix.relic).

### edit_distance, hamming

`edit_distance(a, b)` is the Levenshtein distance: how many single-character inserts, deletes and changes turn `a` into `b`. It counts characters, not bytes.

`edit_distance("kitten", "sitting")` → `3`

`edit_distance("", "abc")` → `3`

Program: [edit_distance.relic](../../examples/ref/strings/edit_distance.relic).

`hamming(a, b)` counts the places where two texts of the same length differ. Different lengths are an error.

`hamming("karolin", "kathrin")` → `3`

Program: [hamming.relic](../../examples/ref/strings/hamming.relic).

### quote

`quote` writes `s` as a Relic string literal: double quotes around it, backslash, quote, newline, tab and carriage return escaped, and braces doubled, so pasting the result into a program gives `s` back.

For the text `say "hi"`, `quote` gives `"say \"hi\""`.

Program: [quote.relic](../../examples/ref/strings/quote.relic).

### ordinal

`ordinal(n)` writes a whole number with its English ending: `st`, `nd`, `rd` or `th`. 11, 12 and 13 take `th`.

`ordinal(1)` → `"1st"`

`ordinal(12)` → `"12th"`

`ordinal(22)` → `"22nd"`

Program: [ordinal.relic](../../examples/ref/strings/ordinal.relic).

### parse_int

`parse_int(s)` is the int `s` holds. `s` must be a string of digits, optionally starting with `+` or `-`. Leading zeros are allowed.

`parse_int("12")` → `12`

`parse_int("-3")` → `-3`

`parse_int("+007")` → `7`

Program: [parse_int.relic](../../examples/ref/strings/parse_int.relic).

### parse_float

`parse_float(s)` is the float `s` holds. `s` may be a decimal, an exponent form, or `inf` or `nan` in either case, each with an optional sign. Spaces are not allowed.

`parse_float("1.5")` → `1.5`

`parse_float("1e-2")` → `0.01`

Program: [parse_float.relic](../../examples/ref/strings/parse_float.relic).

### is_ident

`is_ident(s)` is true when `s` is one or more characters, the first a letter or underscore, and every later one a letter, a digit, or an underscore. Letters are ASCII `a` to `z` in either case.

`is_ident("_tmp2")` → `true`

`is_ident("1a")` → `false`

`is_ident("")` → `false`

Program: [is_ident.relic](../../examples/ref/strings/is_ident.relic).
