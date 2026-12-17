# Standard library

Load a module with `use std/NAME`, then call `NAME.fun(...)`. Modules are
plain Relic in `std/`; the few `host_*` calls they make are the C++ host
([HOST.md](HOST.md)). Errors raise with `fail` and can be caught with
`try` / `catch`. Built-in functions that need no `use` are listed in
[LANGUAGE.md](LANGUAGE.md#built-in-functions).

| Module | For |
|---|---|
| [std/strings](#stdstrings) | searching, counting, splitting into pieces, words or lines, case, capitalizing and truncating, letters and digits, prefixes and suffixes, padding and centering, reversing |
| [std/lists](#stdlists) | map, filter, reduce, scan, sum and product, find, any and all, min and max, count, unique, take and drop, take_while and drop_while, partition, group_by, count_by and unique_by, flatten, zip, union, intersect and difference, chunk, windows, last, mean and median, min_by and max_by, sum_by, rotate, sorting, bisect and insert_sorted, enumerate, concat, intersperse, compact, reject, find_last, count_if, without, dedupe, split_at, take_last, drop_last, flat_map |
| [std/maps](#stdmaps) | values, items and back (from_items), get with a fallback, merge, drop, invert, map_values, filter, pick, find_key, has_value, with, without, omit, compact, map_keys, rename |
| [std/math](#stdmath) | rounding and trunc, roots, trig, degrees and radians, hypot and dist, sign, gcd and lcm, even and odd, lerp, numbers as text with set decimals or in hex, constants, floor division, factorial, binomial coefficients, primes, log10, finite and nan checks, fractional part |
| [std/files](#stdfiles) | text files and folders on the host disk |
| [std/paths](#stdpaths) | joining and splitting `/` paths, their parts, absolute or not, swapping the ext, the path from one folder to another, testing and swapping the extension, replacing the stem, joining a list of parts |
| [std/vfs](#stdvfs) | an in-memory filesystem |
| [std/json](#stdjson) | JSON in and out |
| [std/csv](#stdcsv) | comma-separated tables in and out (RFC 4180) |
| [std/os](#stdos) | args, environment, current folder, exit, a fallback for a missing variable |
| [std/time](#stdtime) | clocks, sleep, a frame timer, UTC calendar dates |
| [std/random](#stdrandom) | seeded random numbers: floats, ints in a range, a chance, picking, shuffling, sampling, a fair coin flip and a weighted pick |
| [std/text](#stdtext) | more text helpers on top of strings |
| [std/io](#stdio) | small file helpers on top of files |
| [std/result](#stdresult) | a success or a failure without try/catch |
| [std/graphics](#stdgraphics) | a window, drawing, input, images, fonts (SDL builds) |

## std/strings

| Call | Returns | Notes |
|---|---|---|
| `find(s, sub)` | int | index of first `sub`, or `-1`. On two strings the host finds it, in time linear in their length (200,000 characters: 0.08 s in 1.0.42, 0.0004 s since 1.0.43). An empty `sub` gives `0`. Two lists work too, finding a run of items: `find([1, 2, 3], [2])` is `1`; `find("hello", "ll")` → `2`; anything else is `strings.find(): text must be a string, got int` (`part` for `sub`; `contains` says `find` too; since 1.0.52). A string paired with a list fails naming the part that does not match it, `strings.find(): part must be a string, got list` (`part must be a list` the other way round; since 1.0.53) |
| `contains(s, sub)` | bool | `find(s, sub) >= 0`, so lists work the same |
| `count(s, sub)` | int | how many times `sub` is in `s`, not overlapping, left to right; an empty `sub` is `strings.count(): part must not be empty` (since 1.0.49) |
| `find_last(s, sub)` | int | where the last `sub` starts, or `-1`; overlaps count (`find_last("aaa", "aa")` is `1`), an empty `sub` is at `len(s)`; linear time (since 1.0.49) |
| `starts_with(s, pre)` | bool | strings, or two lists (a run of items); anything else is `strings.starts_with(): text must be a string, got int` (`prefix` for `pre`; since 1.0.52). A string paired with a list fails naming that side, `strings.starts_with(): prefix must be a string, got list` (`prefix must be a list` the other way; it returned false before) |
| `ends_with(s, suf)` | bool | the same, `suffix` for `suf` |
| `upper(s)` / `lower(s)` | string | ASCII letters only (290,000 characters: 250 ms in 1.0.45, 87 ms since 1.0.46) |
| `capitalize(s)` | string | the first character in upper case (ASCII letters only, as `upper`), the rest as they are (since 1.0.50) |
| `trim(s)` | string | leading and trailing space; looks only at the ends (since 1.0.46; before, it went through every character) |
| `trim_start(s)` / `trim_end(s)` | string | the space at the start only, or at the end only (since 1.0.49) |
| `is_digits(s)` | bool | at least one character, and every one `0` to `9`; no sign or point, ASCII only (since 1.0.50) |
| `reverse(s)` | string | the characters in the other order, whole characters past ASCII too (since 1.0.50) |
| `is_alpha(s)` | bool | at least one character, and every one an ASCII letter (`a` to `z`, either case) (since 1.0.50) |
| `remove_prefix(s, pre)` / `remove_suffix(s, suf)` | string | `s` without `pre` at its start (or `suf` at its end) once, or `s` unchanged when it is not there (since 1.0.50) |
| `words(s)` | list | the pieces between runs of space, tab, newline or CR, never an empty one: `words("  a  b ")` is `["a", "b"]` (since 1.0.50) |
| `split(s, sep)` | list | empty pieces stay (`split("a,,b", ",")` is `["a", "", "b"]`); an empty `sep` splits into characters. Time grows with the length of the text (20,000 lines: 270 ms in 1.0.45, 21 ms since 1.0.46) |
| `lines(s)` | list | split at `"\n"`, with a carriage return (`"\u{d}"`, as Relic has no `\r` escape) before it dropped too, and no empty last line when the text ends with a newline: what `files.lines` gives for a file (since 1.0.49) |
| `join(items, sep)` | string | each item through `str()`; `items` not a list, or `sep` not a string, is `strings.join(): separator must be a string, got int` (since 1.0.52) |
| `replace(s, old, new)` | string | all non-overlapping, left to right (`replace("aaa", "aa", "b")` is `"ba"`); an empty `old` puts `new` between characters; an argument that is not a string is `strings.replace(): new text must be a string, got int` (`text`, `old text`; since 1.0.52) |
| `replace_first(s, old, new)` | string | only the first match is replaced; no match returns the original text; an empty `old` is an error |
| `rsplitn(s, sep, n)` | list | split on at most `n` non-overlapping separators starting from the right, leaving earlier separators in the first piece and returning the pieces in original order; `n` must be a non-negative integer and `sep` cannot be empty |
| `repeat(s, n)` | string | `n` a whole number; 0 or less gives `""` |
| `pad_left(s, width, fill)` / `pad_right(...)` | string | adds `fill` whole until the string is at least `width` long (a longer `fill` can overshoot); an empty `fill` that would have to be added is an error, and so is a `width` of +infinity; a NaN width adds nothing |
| `center(s, width, fill)` | string | `fill` on both sides, as many copies on each or one more on the right, with the checks `pad_left` makes (since 1.0.50) |
| `truncate(s, width, tail)` | string | `s` cut to at most `width` characters, ending in `tail` when cut: `truncate("abcdef", 4, "...")` is `"a..."`, and a tail as wide as `width` or wider is cut to it (`truncate("abcdef", 2, "...")` is `".."`); a `width` that is not a whole number 0 or more is `strings.truncate(): width must be a whole number, 0 or more, got -1` (since 1.0.50) |
| `is_upper(s)` / `is_lower(s)` | bool | at least one ASCII letter, and none of the other case; other characters do not count (`is_upper("A1")` is `true`, `is_upper("1")` is `false`) (since 1.0.50) |
| `is_space(c)` | bool | space, tab, newline, CR |

`upper`, `lower`, `trim`, `split` and `repeat` fail with `strings.upper(): argument must be a string, got int` (since 1.0.28) when given something else (`split` says `text` or `separator`, `repeat` says `text`). Since 1.0.35 `repeat` also wants a whole-number count (`strings.repeat(): count must be a whole number, got 1.5`), and `pad_left` and `pad_right` check `text`, `fill` and `width` (`strings.pad_left(): width must not be infinite`; an infinite width used to pad forever). Their messages start with `strings.` like the rest.

## std/lists

| Call | Returns | Notes |
|---|---|---|
| `map(xs, f)` | list | |
| `filter(xs, keep)` | list | |
| `reduce(xs, f, start)` | any | |
| `scan(xs, f, start)` | list | each step of `reduce` in order: `[f(start, x0), f(f(start, x0), x1), ...]`; `start` is not included, so `[]` gives `[]` |
| `sum(xs)` | number | an item that is not a number is `lists.sum(): item 1 must be a number, got string` (since 1.0.52; `product`, `mean` and `sum_by` say the same with their own name) |
| `mean(xs)` | float | the sum over the count; `lists.mean(): the list is empty` (since 1.0.50); ints whose sum would pass the int range are added as floats (since 1.0.52; it was `int overflow`) |
| `sum_by(xs, f)` | number | `f(x)` for each item added up from `0`, as `sum(map(xs, f))` without the list in between (since 1.0.50) |
| `product(xs)` | number | the items multiplied, `1` for an empty list (since 1.0.50) |
| `index_of(xs, item)` | int | or `-1` |
| `contains(xs, item)` | bool | `index_of(xs, item) >= 0`, so `1` and `1.0` match (since 1.0.49) |
| `unique(xs)` | list | new list without repeats, the first of each kept, in order; strings are checked through a map, so a long list of them stays quick (since 1.0.49), and so are whole numbers under 2^53 (since 1.0.52: 20,000 ints took 4.9 s, now 0.015 s); `==` decides, so `1` and `1.0` are the same item |
| `min(xs)` / `max(xs)` | any | the smallest or largest item by `<` (ints and floats mix, strings compare); `lists.min(): the list is empty`, and a mix `<` refuses fails as `<` does (since 1.0.49) |
| `any(xs, test)` / `all(xs, test)` | bool | whether `test(x)` is true for some item, or for every one; they stop at the first item that decides, and an empty list is `false` for `any` and `true` for `all` (since 1.0.49) |
| `flatten(xs)` | list | one level: the items of each inner list in place of it, other items as they are, so `[[1, [2]], 3]` gives `[1, [2], 3]` (since 1.0.49) |
| `zip(a, b)` | list | `[x, y]` pairs of the items in order, as many as the shorter one has (since 1.0.49); its errors name `a` or `b` |
| `count(xs, item)` | int | how many items are `==` item (since 1.0.50) |
| `chunk(xs, n)` | list | the items in lists of `n`, the last one shorter when they do not divide; `lists.chunk(): size must be a whole number above 0, got 0` otherwise (the number, or the type of a non-number) (since 1.0.50) |
| `find(xs, test)` | any | the first item `test(x)` is true for, or `none`; it stops there (since 1.0.50) |
| `find_index(xs, test)` | int | where that first item is, or `-1` (since 1.0.50) |
| `take(xs, n)` / `drop(xs, n)` | list | the first `n` items (all when there are fewer), or the items after them; `lists.take(): count must be a whole number, 0 or more, got -1` otherwise (`lists.drop()` the same) (since 1.0.50) |
| `take_while(xs, test)` / `drop_while(xs, test)` | list | the items from the front while `test(x)` is true, stopping at the first false one (`test` is not called after it), or the items from that one on |
| `union(a, b)` / `intersect(a, b)` / `difference(a, b)` | list | `a` and `b` as sets: no item twice, in the order items first came (`a`, then `b`); items match by `==`, so `1` and `1.0` are one item and the first is kept. Strings are found through a map, other items one by one. `lists.union(): a must be a list, got int` (`b` for the second) |
| `partition(xs, test)` | list | `[yes, no]`: the items `test(x)` is true for and the rest, each in order (since 1.0.50) |
| `group_by(xs, key)` | map | each `key(x)` to the list of items with that key, in order; `lists.group_by(): key must give a string, got int` otherwise (since 1.0.50) |
| `unique_by(xs, key)` | list | the first item for each `key(x)`, in order, with `key` called once per item; `lists.unique_by(): key must give a string, got int` otherwise |
| `count_by(xs, key)` | map | each `key(x)` to how many items have that key, keys in the order they first came; `lists.count_by(): key must give a string, got int` otherwise (since 1.0.50) |
| `min_by(xs, key)` / `max_by(xs, key)` | any | the item whose `key(x)` is smallest or largest by `<`, the first of equal ones; `key` is called once per item (since 1.0.52; the first was called twice); `lists.min_by(): the list is empty` (since 1.0.50) |
| `median(xs)` | number | the middle item once sorted, as it is, for an odd count; the mean of the two middle items, as a float, for an even count. `lists.median(): the list is empty`, and `lists.median(): item 1 must be a number, got string` |
| `last(xs)` | any | the last item; `lists.last(): the list is empty` (since 1.0.50) |
| `windows(xs, n)` | list | every run of `n` items in a row, in order (`windows([1, 2, 3], 2)` is `[[1, 2], [2, 3]]`); fewer than `n` items give `[]`, and a size that is not a whole number above 0 is `lists.windows(): size must be a whole number above 0, got 0` (since 1.0.50) |
| `rotate(xs, n)` | list | the first `n` items moved to the end (`rotate([1, 2, 3], 1)` is `[2, 3, 1]`); a negative `n` moves the last ones to the front, and `n` wraps round (since 1.0.50) |
| `reverse(xs)` | list | new list; a string's characters or a map's keys work too (since 1.0.52; a map was an error) |
| `copy(xs)` | list | shallow; of a string or a map, a list of its characters or keys (since 1.0.52; a string gave the string back, a map was an error) |
| `sort(xs)` | list | new list, stable. A list of only numbers or only strings is sorted by the host, in the same order (100,000 ints: 0.94 s in 1.0.42, 0.012 s since 1.0.43); other lists go through `sort_by` |
| `bisect(xs, item)` | int | for a sorted `xs`, the index of the first item that is not `<` `item` (before equal ones), or `len(xs)`; a binary search. `item` must be a number or a string (`lists.bisect(): item must be a number or a string, got none`), and comparing it with the items has the usual errors, such as `cannot compare an int and a string` |
| `insert_sorted(xs, item)` | list | a new sorted list with `item` after any equal items, so building a list one item at a time gives what `sort` gives; `xs` is unchanged. Same `item` rules as `bisect` |
| `sort_by(xs, less)` | list | `less(a, b)` is bool. `sort` and `sort_by` take a string's characters or a map's keys too (since 1.0.52; both failed on a map, and `sort_by` on a string) |
| `enumerate(xs)` | list | `[index, item]` pairs from 0; a string gives its characters and a map its keys |
| `concat(parts)` | list | one list from a list of lists, in order; an item that is not a list is an error |
| `intersperse(xs, sep)` | list | `sep` between the items, not before the first or after the last; an empty list stays empty |
| `compact(xs)` | list | the items that are not `none`, in order; `false`, `0` and `""` stay |
| `reject(xs, test)` | list | the items `test(x)` is not true for, in order |
| `find_last(xs, test)` | any | the last item `test(x)` is true for, or `none` |
| `count_if(xs, test)` | int | how many items `test(x)` is true for; an empty list is 0 |
| `without(xs, item)` | list | a new list without the items `==` `item` (`1` and `1.0` both go); `xs` is unchanged |
| `dedupe(xs)` | list | consecutive duplicates removed; items match by `==`, and a later copy that is not adjacent stays |
| `split_at(xs, n)` | list | `[the first n items, the rest]`; `n` past the end takes everything and leaves the rest empty |
| `take_last(xs, n)` | list | the last `n` items, or all of them when there are fewer |
| `drop_last(xs, n)` | list | the items with the last `n` dropped, or `[]` when `n` is at least the length |
| `flat_map(xs, f)` | list | the lists `f(x)` returns, joined into one; `f` must give a list |

`fun_add` and `natural` are also visible: they are the helpers behind `sum` and
`sort`, not meant to be called.

A list, a string (its characters) or a map (its keys) can be passed as `xs`. `min`, `max` and `last` on a map failed with `map keys must be strings` before 1.0.50; now they look at its keys too.
Anything else fails with the function's name: `lists.map(): xs must be a list,
got int` (since 1.0.49; before, `cannot loop over an int` or `len(): cannot
get the length of an int` from inside). A function argument that is not one
fails the same way, even on an empty list: `lists.map(): f must be a function,
got int` (since 1.0.52; it was `cannot call an int`), and `filter`, `any`,
`find`, `sort_by` and the `_by` helpers name `keep`, `test`, `less` or `key`.

## std/maps

| Call | Returns | Notes |
|---|---|---|
| `values(m)` | list | insertion order |
| `items(m)` | list | `[key, value]` pairs |
| `get(m, k, fallback)` | any | fallback when `k` missing; a key that is not a string is `maps.get(): key must be a string, got int` (since 1.0.52, and the same for `drop` and `pick`, which says `key 1` for the second key) |
| `merge(a, b)` | map | new map; **`b` wins** on shared keys |
| `map_values(m, f)` | map | new map, the same keys in order, each value `f(value)` (since 1.0.50) |
| `filter(m, keep)` | map | new map of the entries `keep(key, value)` is true for, in order (since 1.0.50) |
| `pick(m, ks)` | map | new map of the keys in the list `ks` that `m` has, in the order of `ks`; a missing key is left out (since 1.0.50) |
| `find_key(m, v)` | string or none | the first key, in order, whose value `==` `v`, or `none` (since 1.0.50) |
| `has_value(m, v)` | bool | whether some value `==` `v`; `1` and `1.0` match, as for `find_key` (since 1.0.50) |
| `invert(m)` | map | each value to its key; every value must be a string (`maps.invert(): the value of k must be a string, got int`), and of two keys with one value the later wins (since 1.0.50) |
| `from_items(pairs)` | map | new map from `[key, value]` pairs, the reverse of `items`; a later pair with the same key wins, and an item that is not a two-item list with a string key fails as `maps.from_items(): item 2 must be a [string key, value] pair, got a list of length 3` (or `got a key of type int`, `got string`), counting from 0 (since 1.0.49) |
| `drop(m, k)` | bool | removes `k` in place if it is there (`true`), else `false`; for code where a function of its own named `remove` hides the built-in, like `std/vfs` (since 1.0.42) |
| `with(m, k, v)` | map | a new map with `k` set to `v`; an existing key stays where it is and a new key goes at the end; `m` is unchanged |
| `without(m, k)` | map | a new map without `k`; a missing key is not an error and `m` is unchanged |
| `omit(m, keys)` | map | a new map without every key in the list; a missing key is skipped and the rest stay in order |
| `compact(m)` | map | a new map without the keys whose value is `none`; `false`, `0` and `""` stay |
| `map_keys(m, f)` | map | a new map with each key put through `f`; `f` must give a string, and two keys must not land on one |
| `rename(m, old, new)` | map | a new map with `old` renamed to `new` in the same place; `old` must be there and `new` must not, unless the names are the same |

Each one fails with its own name when given something that is not a map: `maps.values(): m must be a map, got int` (since 1.0.49). Before, most failed inside with `cannot loop over an int`, and `get` on a list quietly gave back the fallback.
`map_values` and `filter` check their function the same way: `maps.filter(): keep must be a function, got int` (since 1.0.52; it was `cannot call an int`, and an empty map let it through).

## std/math

| Call | Returns |
|---|---|
| `abs(x)`, `min(a, b)`, `max(a, b)`, `clamp(x, lo, hi)` | number |
| `floor(x)`, `ceil(x)`, `round(x)` | int; `round` takes halves up, so `round(-2.5)` is `-2`; an int comes back as it is; nan, an infinity or a float past the int range is `math.floor(): number is out of the int range` |
| `sqrt(x)`, `pow(x, y)`, `sin(x)`, `cos(x)`, `exp(x)`, `log(x)` | float; outside their domain nan or an infinity, not an error (`sqrt(-1)` is `nan`, `log(0)` is `-inf`); anything but a number is `math.sqrt(): argument must be a number, got string` (`pow` says `base` for `x` and `power` for `y`) |
| `sign(x)` | int: `-1`, `0` or `1` (`-0.0` is `0`); nan comes back as nan (since 1.0.49) |
| `gcd(a, b)` | int: the greatest common divisor of two ints, never negative; `gcd(0, 0)` is `0`; `-2^63` works (`gcd(-2^63, 6)` is `2`, since 1.0.52) except where the result would be 2^63, `math.gcd(): the result, 2^63, is out of the int range`; anything but ints is an error naming the argument, `math.gcd(): b must be an int, got float` (since 1.0.50) |
| `lcm(a, b)` | int: the least common multiple of two ints, never negative, `0` when either is `0`; the same error as `gcd` otherwise, `math.lcm(): a must be an int, got string` (since 1.0.50). `lcm` of `-2^63` and any non-zero int is `int overflow` (the result is at least 2^63); it named `math.abs` before |
| `is_even(x)` / `is_odd(x)` | bool: for an int, negative ones too; `math.is_even(): argument must be an int, got float` otherwise (since 1.0.50) |
| `lerp(a, b, t)` | number: `a + (b - a) * t`, so `t` of `0` is `a` and `1` is `b`; it is not clamped (since 1.0.50) |
| `hypot(x, y)` | float: `sqrt(x * x + y * y)`, the distance from `(0, 0)` to `(x, y)` (since 1.0.50); since 1.0.52 without overflow or underflow on the way, so `hypot(1e200, 1e200)` is `1.4142135623731e+200`, not `inf` |
| `fixed(x, places)` | string: `x` with exactly `places` digits after the point, `places` an int from 0 to 15; `fixed(3.14159, 2)` → `"3.14"`, `fixed(2, 1)` → `"2.0"`. An int is exact. A float rounds its exact value with halves away from 0, so `fixed(0.125, 2)` → `"0.13"` and `fixed(2.675, 2)` → `"2.67"` (the float is 2.67499999...). A result of 0 has no minus sign. nan, an infinity, a float of 2^63 or more in size and a bad `places` are errors: `math.fixed(): places must be an int from 0 to 15, got 16` |
| `hex(n)` | string: an int in base 16, lower case, no prefix; `hex(255)` → `"ff"`, `hex(-255)` → `"-ff"`; every int works; anything else is `math.hex(): argument must be an int, got float` |
| `dist(x1, y1, x2, y2)` | float: the distance from `(x1, y1)` to `(x2, y2)`, `hypot` of the differences (since 1.0.50) |
| `radians(deg)` / `degrees(rad)` | float: an angle in degrees as radians, for `sin` and `cos`, and back (since 1.0.50) |
| `trunc(x)` | int: `x` with its fraction dropped, toward 0 (`trunc(-2.7)` is `-2`, `floor` gives `-3`), and `math.trunc(): number is out of the int range` for nan, an infinity or a float past the int range (since 1.0.50) |
| `is_whole(x)` | bool: an int, or a float with nothing after the point (`2.0`, `1e300`); an infinity counts, since it equals its own floor, and nan does not; not a number is an error |
| `pi` `e` | float constants |
| `div_floor(a, b)` | int | `a / b` rounded down, for every int, including past 2^53 where `/` is not exact; `b` of 0 is an error, and `-2^63 / -1` does not fit |
| `factorial(n)` | int | `n!` for an int from 0 to 20 (`0!` is 1); `21!` does not fit |
| `comb(n, k)` | int | the binomial coefficient `C(n, k)`; `k` is from 0 to `n`, and a result past the int range is an error (`C(67, 33)` is the first that does not fit) |
| `is_prime(n)` | bool | whether an int is prime, for every int (Miller-Rabin with a fixed set of bases that covers the whole range); negatives, 0 and 1 are not |
| `log10(x)` | float | base-10 logarithm; outside the domain `nan` or `-inf`, as `log` |
| `is_finite(x)` | bool | true for an int, or a float that is not `nan` and not an infinity |
| `is_nan(x)` | bool | true only for `nan`; an infinity is not `nan` |
| `is_inf(x)` | bool | true for `+inf` and `-inf`; `nan` is not an infinity |
| `approx(a, b, eps)` | bool | whether `a` and `b` differ by at most `eps`; `eps` must be finite and 0 or more; `nan` and infinities are not close |
| `fract(x)` | float | the fractional part in `[0, 1)`, `x - floor(x)`; an int is `0.0`, and so is a float at 2^53 or past |

`abs`, `sign`, `floor`, `ceil` and `round` fail with `math.abs(): argument must be a number, got string` (since 1.0.28) when `x` is not a number, and `abs` of the int `-2^63`, which has no int on the plus side, is `math.abs(): the result, 2^63, is out of the int range` (since 1.0.52; it was `int overflow`). `min`, `max` and `clamp` compare with `<`, so they take anything that compares, and their errors are the language's (`cannot compare a string and an int`). `clamp(x, lo, hi)` is `min(max(x, lo), hi)`, so with `lo` above `hi` it gives `hi`.

## std/files

Paths are relative to where `relic` runs. Caught errors use the std name
(`files.list(): cannot list x`), not the `host_*` name.

| Call | Returns | On failure |
|---|---|---|
| `read(path)` | string | `cannot open {path}` (also for a folder) |
| `write(path, text)` | none | `cannot write {path}` |
| `append_text(path, text)` | none | `cannot write {path}` |
| `lines(path)` | list of strings | same as `read`; then `strings.lines` of the text (CRLF read as LF, no empty last line) |
| `exists(path)` | bool | never fails; true for a file **or** a folder |
| `list(path)` | list of names | sorted; `cannot list {path}` |
| `is_dir(path)` | bool | never fails (`false` if missing) |
| `make_dir(path)` | none | parents too; **ok if it already exists**; `cannot make folder {path}` |
| `remove(path)` | none | file or **empty** folder; fails if missing, or if the folder still has entries: `cannot remove {path}` |
| `remove_tree(path)` | none | folder and contents, or one file; **missing path is a no-op**; a link is removed as the link, and what it points at is left alone (since 1.0.52; before, a link to a folder was followed and emptied, and a link to nothing made it fail) |
| `rename(from, to)` | none | `cannot rename {from}`; a folder is not renamed |
| `size(path)` | int (bytes) | `cannot get the size of {path}` (also for a folder) |

## std/paths

Always `/`. A `\` in input is read as `/`.

| Call | Returns | Example |
|---|---|---|
| `join(a, b)` | string | `join("a", "b")` → `"a/b"`; absolute `b` wins |
| `base(p)` | string | `"a/b.txt"` → `"b.txt"`; a path ending in `/` gives `""` |
| `dir(p)` | string | `"a/b.txt"` → `"a"`; no slash → `""`; doubled slashes before the name go too, `"a//b"` → `"a"` (since 1.0.52; it was `"a/"`), and only slashes → `"/"` |
| `ext(p)` | string | with the dot: `".txt"`, or `""`; leading dots belong to the name, so `".hidden"` and `".."` have none (`".."` gave `"."` before 1.0.35) |
| `stem(p)` | string | `"b.txt"` → `"b"`, `"a.tar.gz"` → `"a.tar"`; a dotfile such as `".bashrc"` keeps its whole name |
| `normalize(p)` | string | collapses `.` and `..` |
| `parts(p)` | list | the names in `normalize(p)` in order, with `"/"` first for an absolute path; `.` gives `[]` (since 1.0.50) |
| `is_abs(p)` | bool | whether `p` starts with `/` (or `\`); `""` is not (since 1.0.50) |
| `with_ext(p, e)` | string | `p` with its `ext` swapped for `e`: `with_ext("a/b.txt", ".md")` → `"a/b.md"`; `".hidden"` gets one added, and `""` takes it off (since 1.0.50); since 1.0.52 an `e` that is not `""` must start with a dot and hold no `/` or `\`: `with_ext("a.md", "txt")` is `paths.with_ext(): ext must be "" or start with a dot and hold no /, got "txt"` (it gave `"atxt"`) |
| `relative(base, target)` | string | the path from the folder `base` to `target`, with `..` to go up: `relative("/a/b", "/a/c/d")` → `"../c/d"`, the same folder → `"."`; both absolute or both relative, else `paths.relative(): both paths must be absolute, or both relative, got /a and b`, and a `base` with `..` that climbs past its start is `paths.relative(): base must not go up past its start, got ../a` (since 1.0.50) |
| `has_ext(p, e)` | bool | whether the extension is `e`, as `.txt` or `txt`; `""` means there is none |
| `with_stem(p, stem)` | string | `p` with its stem replaced; the directory and the extension stay, and `stem` must not hold `/` |
| `join_all(parts)` | string | `join` of every part, left to right; an absolute part replaces what came before it; an empty list is `""` |
| `split_ext(p)` | list | `[p without its extension, the extension]`; the dot stays on the extension, and a dotfile stays in one piece |

A path that is not a string fails with the function's name: `paths.base(): path must be a string, got int` (since 1.0.49; before, `cannot loop over an int` from inside).


## std/vfs

In-memory virtual filesystem (M11). The M0N0LITH-2 apps share one. Not the host disk; use
`std/files` for that. Create one with `vfs.new()`, then pass it as the first
argument. Paths use `/` and are normalized (`std/paths`). `new()` seeds
`/home/welcome.txt` and an empty `/tmp`.
A path that is not a string fails with the function's name: `vfs.read(): path must be a string, got int` (`rename` says `from` or `to`; since 1.0.52; before, `cannot loop over an int` from inside).
A first argument that is not a vfs is `vfs.read(): fs must be a vfs from vfs.new(), got int` (since 1.0.52; before, `cannot read a field of an int`).

| Call | Returns | On failure |
|---|---|---|
| `new()` | vfs | |
| `exists(fs, path)` | bool | never fails for a string path; a path that goes through a file (`/home/welcome.txt/x`) is not there |
| `is_dir(fs, path)` | bool | never fails (`false` if missing) |
| `list(fs, path)` | list of names | sorted; a new list each call. The last 8 folders of 64 names or more keep their sorted names until they change, so listing the same big folder again skips the sort (3,000 names: 0.14 ms; sorting them on the host takes about 0.5 ms since 1.0.43, 9.4 ms before); `cannot list {path}` |
| `entries(fs, path)` | list of `[name, is_folder]` | in `list`'s order, so a file browser needs no `is_dir` per name; `cannot list {path}` (since 1.0.42) |
| `read(fs, path)` | string | `cannot read {path}` |
| `write(fs, path, text)` | none | `cannot write {path}`; `text` must be a string, `vfs.write(): text must be a string, got int` (since 1.0.52; before, any value was kept) |
| `append(fs, path, text)` | none | creates the file if missing; `cannot append {path}`; `text` must be a string, as for `write` (since 1.0.52) |
| `make_dir(fs, path)` | none | parents too; ok if it already exists; `cannot make folder {path}` |
| `remove(fs, path)` | none | file or **empty** folder; `cannot remove {path}` |
| `remove_tree(fs, path)` | none | folder and contents, or one file; **missing path is a no-op** (except `/`) |
| `rename(fs, from, to)` | none | `cannot rename {from}`, also when `to` exists or is inside `from` |
| `size(fs, path)` | int | length of the file text; `cannot get the size of {path}` |
| `is_file(fs, path)` | bool | true when `path` is a file; a missing path and a folder are false |
| `copy(fs, from, to)` | none | copy the text of one file onto another; `from` must be a file and folders are not copied |
| `snapshot(fs)` | string | the whole tree as one portable length-prefixed string, empty folders included, entries in sorted order |
| `restore(text)` | vfs | a new vfs holding exactly what `snapshot` exported; re-exporting gives identical bytes; a damaged snapshot fails naming the problem, as `vfs.restore(): truncated snapshot` |

## std/json

Objects become maps (key order kept). Arrays become lists. `null` is `none`.

| Call | Returns | On failure |
|---|---|---|
| `encode(v)` | string | `json: cannot encode a {type}` for function/module, `json: cannot encode a list that holds itself` (or `map`) for a value inside itself (since 1.0.52; it went on to the recursion limit), `json: cannot encode inf or nan` for those floats; a float is written as `str()` writes it when that reads back as the same float, else (since 1.0.47) with 16 or 17 significant digits, the fewest that do (`0.1 + 0.2` is `0.30000000000000004`, `str()` says `0.3`) |
| `pretty(v)` | string | same; 2-space indent |
| `decode(text)` | value | `json: {what} at {N}` where `N` is a character index; since 1.0.47 a raw control character (U+0000 to U+001F, such as a tab or a newline) inside a string is `json: control character in string at N`, as JSON wants them escaped (`\t`, `\n`, `\u0000`; before, they were read as they were); numbers follow JSON's grammar (no leading zeros, no `+`, digits after `.` and `e`, no `NaN`, `Infinity` or hex); where no value can start (after a trailing comma, at a `+`, `NaN` or `Infinity`) it is `expected a value` (since 1.0.52; was `bad number`); since 1.0.36 a number too small for a normal float (one `encode` wrote for a subnormal, or `1e-400`) reads as that float or `0.0`, and one too large is still `bad number`; a value that is not a string is `json.decode(): text must be a string, got int` (since 1.0.37) |
| `at(v, path)` | any | the value at the end of `path`, a list of string keys and int indexes; a missing key or a bad index is an error; an empty path gives `v` |
| `kind(v)` | string | `"null"`, `"bool"`, `"number"`, `"string"`, `"array"` or `"object"`; a function or a module is an error |
| `replace(v, path, value)` | any | a copy of `v` with the value at `path` swapped for `value`; the path must lead to a value that is there |
| `add(v, path, value)` | any | a copy of `v` with a new key (the key must not be there) or a new list item at an index from 0 to the length |
| `remove(v, path)` | any | a copy of `v` without the value at `path`; later list items move down one |
| `move(v, source, target)` | any | a copy of `v` with the value at `source` taken out and put in at `target`, read in the document without it; a value cannot move inside itself |

The four editing calls never change `v` and share no list or map with it or with `value`. A bad path is `json.add(): missing key "x"`, `index 5 is outside a list of length 2`, `step 1 must be an int index, got string`, `step 2 needs a list or a map, got int`, `path must be a list, got string` or `path must not be empty`, with the name of the call in front. See the [json reference](stdlib/json.md#editing-nested-values).

`catch err` after a bad `decode` gives `{message, line, col}`. The useful
part is `err.message` (includes the `at N` index). `line` / `col` point at
the `fail` inside `std/json`, not at a spot in the JSON text.

Since 1.0.47, `decode(encode(v)) == v` for every value `encode` takes, floats
included (before, a float that needs 16 or 17 digits, such as
`-90071992547409.92`, came back as its 15-digit neighbor). `encode` always
escapes control characters, so what it writes is still read back.

## std/csv

Comma-separated text as RFC 4180 has it. A field may be wrapped in double
quotes; inside them a quote is written twice, and the separator and line breaks
are plain text. Lines end in LF or CRLF; a CR on its own is kept as text.
`sep` is one character, `","` when left out, and not a quote or a line break.

| Call | Returns | Notes |
|---|---|---|
| `parse(text, sep)` | list of rows | each row a list of strings; a line break after the last row adds no row, and an empty line in the middle is a row with one empty field: `parse("a\n\nb")` → `[["a"], [""], ["b"]]` |
| `records(text, sep)` | list of maps | the rows after the first, keyed by the first row's names; empty lines are skipped; `csv.records(): row 3 has 1 field, the header has 2`; `csv.records(): the header has "a" twice` |
| `write(rows, sep)` | string | each row's fields joined by `sep`, with `"\n"` after every row. A field is quoted when it holds `sep`, a quote, a CR or a LF, or starts or ends with a space; a row of one empty field is written `""`. Ints, floats and bools are written as `str()` shows them and `none` as an empty field; anything else is `csv.write(): row 1, field 1 must be a string, number, bool or none, got map` |

- `parse` errors give the line and column (characters from 1):
  `csv.parse(): line 1, column 2: a quote inside an unquoted field; quote the whole field and write the quote twice`,
  `... text after a closing quote; put a separator or a line break here`, and
  `... this quoted field is not closed` at the opening quote.
- `parse(write(rows))` gives the rows back with every field a string. An empty
  row comes back as one empty field.
- Python's `csv` module reads what `write` writes and `parse` reads what Python
  writes, CRLF included (checked on 300 random tables).


### Column and header

| Call | Returns | Notes |
|---|---|---|
| `column(rows, index)` | list | the values in column `index` (from 0), top to bottom; a short row is an error |
| `headers(text, sep)` | list | the first row, the names `records` keys by; an empty text is an error |

## std/os

| Call | Returns | Notes |
|---|---|---|
| `args()` | list of strings | words after the file name |
| `env(name)` | string or `none` | |
| `cwd()` | string | `/` separators |
| `exit(code)` | never returns | flushes output first; `code` must be a whole number (`os.exit(): code must be a whole number`); the system keeps only part of it, so on Linux and macOS `-1` exits with 255 and `256` with 0 |
| `program()` | string | path of this executable |
| `run(argv, cwd, stdin, env)` | map | starts a program and waits; `argv` is the program and its arguments (a list of strings, not a shell command); `cwd` is the working folder or `""` for this one; `stdin` is the bytes on standard input (`""` is empty, not the terminal); `env` is extra variables, a map of strings. Returns `{code, out, err}`: the exit code and the bytes written. `code` is 0 to 255 on Linux and macOS. A bad argument is `os.run(): argv must be a list, got int` (and the same shape for `cwd`, `stdin`, `env`, and `argv item 0`). A program that cannot be started is `os.run(): cannot run PATH`; a missing folder is `os.run(): cannot use folder PATH` |
| `read_line()` | string or `none` | the next line of standard input (see below) |
| `prompt(text)` | string or `none` | `read_line()`, after showing `text` when stdin is a terminal |
| `env_or(name, fallback)` | any | the value of `name`, or `fallback` when it is not set; an empty value is kept |
| `has_env(name)` | bool | whether `name` is set, even when the value is empty |

`os.args()` is the same list as the built-in `args()`. Prefer `os.args()` in
modules; `args()` is also fine at the top level of a script.

**Standard input** (1.0.31). `read_line()` gives the next line without its line
end, which is `"\n"` or `"\u{d}\n"` (CR LF), and `none` once the input has run out (and
on every call after that). So a line of text comes back as a string, even an
empty one (`""`), and `none` can only mean the end:

```
use std/os
let total = 0
while true
    let line = os.read_line()
    if line == none
        break
    total = total + num(line)
print(total)
```

- Only the line end is cut: spaces and tabs stay, and a lone carriage return
  (`"\u{d}"`) that is not followed by `"\n"` stays. A last line with no newline at the end of the input
  comes back as it is; an input that ends with a newline has no extra empty line.
- Lines can be any length and hold any bytes, as in `files.read`: bytes that are
  not valid UTF-8 and NUL bytes come through unchanged, and so does a Ctrl-Z byte.
  On Windows the input is read in binary mode, so nothing is translated.
- `prompt(text)` is for programs that talk to a person. The text is written to
  the program's output and shown at once, but only when stdin is a terminal;
  with input from a pipe or a file it is left out, so a program prints the same
  with or without a prompt. When the input ends on a terminal (Ctrl-D) a newline
  follows the prompt, so the shell prompt starts on a fresh line. `text` must be a
  string: `os.prompt(): prompt must be a string, got int`.
- A program, the REPL and `selfhost/run.relic` read the same standard input in
  order, so a line the REPL reads is not seen by the program and the other way
  round.
- The name is the one the other `os` and `files` calls would give it: `read_line`,
  like `files.lines`, and the `host_read_line(prompt)` primitive underneath
  (a bare `os.read_line()` is `host_read_line("")`).

## std/time

Times are in seconds (floating point).

| Call | Returns | Notes |
|---|---|---|
| `now()` | float | UTC seconds since 1970 |
| `clock()` | float | steady clock; only differences mean anything |
| `since(start)` | float | `clock() - start`; `start` must be a number (`time.since(): start must be a number, got string`, since 1.0.52) |
| `sleep(ms)` | none | milliseconds |
| `timer()` | map | `{last, fps, frames, window}` |
| `tick(t)` | float | seconds since last tick; updates `t.fps`; a `t` that is not from `timer()` is `time.tick(): t must be a timer from time.timer(), got int` (since 1.0.52, and the same for `limit`) |
| `limit(t, fps)` | none | sleeps so frames run no faster than `fps`, a number above 0; anything else is `time.limit(): fps must be a number above 0, got 0` (since 1.0.52; `0` was a division by zero) |

Frame timer: `let t = time.timer()`, then each frame `let dt = time.tick(t)`.
`t.fps` is averaged over about one second of frames (it stays `0` until that
window fills). Call `time.limit(t, 60)` at the end of a frame to cap the rate.
`limit` measures from `t.last` (set by the last `tick`), so call `tick` then
draw then `limit`.

### Dates

UTC only, years 1 to 9999, no leap seconds (as `now()` counts). `secs` is
seconds since 1970-01-01 00:00:00 UTC, an int or a float; a float's fraction is
dropped, rounding down.

| Call | Returns | Notes |
|---|---|---|
| `date(secs)` | map | `{year, month, day, hour, minute, second, weekday, yday}`; `weekday` is 1 (Monday) to 7 (Sunday), `yday` 1 to 366 |
| `from_date(year, month, day, hour, minute, second)` | int | seconds since 1970; `hour`, `minute` and `second` default to 0; each part must be an int in range: `time.from_date(): day must be from 1 to 28 in 2023-02, got 29` |
| `iso(secs)` | string | ISO 8601 in UTC: `iso(0)` → `"1970-01-01T00:00:00Z"` |
| `parse_iso(text)` | int | reads `"YYYY-MM-DDTHH:MM:SSZ"` or `"YYYY-MM-DD"` (midnight); anything else is `time.parse_iso(): expected YYYY-MM-DD or YYYY-MM-DDTHH:MM:SSZ, got "..."`, and a date that does not exist gets the `from_date` error |
| `is_leap(year)` | bool | Gregorian: `is_leap(1900)` → `false`, `is_leap(2000)` → `true` |
| `days_in_month(year, month)` | int | 28 to 31; `days_in_month(2024, 2)` → `29` |
| `add_days(secs, days)` | int | `secs` moved by whole UTC days; `days` may be negative; a result outside years 1 to 9999 is an error |
| `days_between(a, b)` | int | whole UTC days from `a` to `b` (day numbers, so the time of day does not count); a later `a` is negative |
| `start_of_day(secs)` | int | midnight UTC at the start of the day that holds `secs` |
| `weekday_name(day)` | string | English name of a weekday from `date`; 1 is Monday and 7 is Sunday |
| `month_name(month)` | string | English name of a month number from 1 to 12 |
| `count_weekdays(a, b)` | int | weekdays (Monday to Friday) in the UTC days from `a` up to but not including `b`; a later `a` is negative |
| `count_weekend_days(a, b)` | int | weekend days between two moments, with the same day and sign rules |
| `count_weekday(a, b, weekday)` | int | how often one weekday (1 is Monday, 7 is Sunday) falls between two moments |
| `add_weekdays(secs, n)` | int | `secs` moved by whole weekdays, stepping over weekends and keeping the time of day |
| `next_weekday(secs, weekday)` | int | same time of day on that weekday strictly after the day that holds `secs` |
| `prev_weekday(secs, weekday)` | int | same time of day on that weekday strictly before the day that holds `secs` |
| `weekday_on_or_after(secs, weekday)` | int | that weekday on or after the day that holds `secs` |
| `weekday_on_or_before(secs, weekday)` | int | that weekday on or before the day that holds `secs` |
| `nth_weekday_of_month(year, month, weekday, n)` | int | midnight UTC on the nth given weekday of a month; negative `n` counts back from the last day |
| `weekdays_in_month(year, month)` | int | weekdays in a calendar month |
| `count_weekday_in_month(year, month, weekday)` | int | how often one weekday falls in a calendar month |
| `months_between(a, b)` | int | month of `b` minus month of `a`; the day and time of day do not count |
| `quarters_between(a, b)` | int | quarter of `b` minus quarter of `a` |
| `years_between(a, b)` | int | year of `b` minus year of `a` |
| `weeks_between(a, b)` | int | Monday-start week of `b` minus week of `a` |
| `add_interval(secs, unit, n)` | int | move by a named interval: `"minute"`, `"hour"`, `"day"`, `"weekday"`, `"week"`, `"month"`, `"quarter"` or `"year"` |
| `align_down(secs, unit)` | int | start of the calendar interval that holds `secs`; `"weekday"` is not an alignment unit |
| `align_up(secs, unit)` | int | `secs` on a boundary, otherwise the start of the next interval |
| `intervals_between(a, b, unit)` | int | named intervals from `a` to `b`; `"weekday"` counts weekdays |

Outside the years 1 to 9999 is `time.date(): secs must be in the years 1 to 9999, got 253402300800`. Every number then stays below 2^53, so the arithmetic is exact on every engine. Local time zones are not covered.

## std/random

Seeded random numbers. A generator is a map from `new(seed)`; every other call
takes it first and moves it on. The same seed gives the same numbers on the VM,
the tree-walker, the self-hosted interpreter and compiled programs, so a run can
be replayed. For numbers that differ each run, seed from the clock:
`random.new(int(time.now() * 1000))`.

| Call | Returns | Notes |
|---|---|---|
| `new(seed)` | generator (map) | `seed` is any int; `random.new(): seed must be an int, got float` |
| `float(r)` | float | above 0 and below 1, never either end |
| `below(r, n)` | int | from `0` to `n - 1`; `n` an int from 1 to 4294967087 (`random.below(): n must be from 1 to 4294967087, got 0`) |
| `range(r, lo, hi)` | int | from `lo` to `hi - 1`, the numbers in `lo..hi`; `hi` must be above `lo` (`random.range(): hi must be above lo, got 5..5`) and `hi - lo` at most 4294967087 |
| `chance(r, p)` | bool | `true` with probability `p`, a number from 0 to 1: `0` is never, `1` is always |
| `pick(r, xs)` | any | one item of a list, each equally likely; `random.pick(): the list is empty` |
| `shuffle(r, xs)` | list | a new list in a random order; `xs` is left as it is |
| `sample(r, xs, k)` | list | `k` items from different places in `xs`, in the order drawn; `k` from 0 to `len(xs)` |
| `boolean(r)` | bool | `true` or `false`, each half the time; fairer than `chance(r, 0.5)`, which goes through a float |
| `weighted(r, items, weights)` | any | one item, with probability proportional to the matching weight; every weight is an int above 0, and the two lists are the same length |
| `normal(r, mean, stddev)` | float | a normal draw with that mean and standard deviation; `stddev` must be above 0 (`random.normal(): stddev must be above 0, got 0`) |
| `exponential(r, rate)` | float | an exponential draw above 0 with mean `1 / rate`; `rate` must be above 0 (`random.exponential(): rate must be above 0, got 0`) |

- The generator is L'Ecuyer's MRG32k3a, with a period of about 2^191. Its
  products stay below 2^53, so it is plain int arithmetic and needs no `host_*`
  call. Ints are drawn again when they fall in the last partial block, so
  `below`, `range`, `pick`, `shuffle` and `sample` favour no result.
  `normal` (Marsaglia polar) and `exponential` (inverse transform) need a log
  and a square root; both are plain float arithmetic in `std/random`, so a
  seed gives the same draws on every engine.
- Not for secrets: someone who sees enough numbers can work out the next ones.
- `r` must come from `new` (`random.float(): r must be a generator from random.new(), got none`).
  `xs` must be a list (`random.pick(): xs must be a list, got string`).
- Two seeds give the same numbers only when they differ by a multiple of both
  moduli (about 1.8e19). The first 16 numbers after seeding are dropped, so
  seeds next to each other do not start alike.

## std/text

More text helpers on top of `std/strings`. Case that looks at words, splitting once, indent, and editor coordinates.

| Call | Returns | Notes |
|---|---|---|
| `is_blank(s)` | bool | true when `s` is empty or only space, tab, newline or CR |
| `partition(s, sep)` | list | `[before, sep, after]` for the first `sep`, or `[s, "", ""]` when it is not there; an empty `sep` is an error |
| `replace_first(s, old, new)` | string | `s` with the first `old` replaced by `new`; no match leaves `s` as it is; an empty `old` is an error |
| `title(s)` | string | each word with an ASCII capital first letter and the rest lower case; spaces stay, including runs of them |
| `indent(s, prefix)` | string | `prefix` at the start of every line; a final newline is kept and an empty text stays empty |
| `offset_to_position(s, offset)` | list | zero-based `[line, column]` for a code-point offset |
| `position_to_offset(s, line, column)` | int | code-point offset for a zero-based line and column |
| `line_range(s, first, last)` | string | lines from `first` up to `last`, keeping their original endings |
| `splice_lines(s, first, last, replacement)` | string | replaces the same range with `replacement` as given |

Editor coordinates recognize LF, CRLF, and bare CR. See the [text reference](stdlib/text.md#editor-coordinates) for the bounds and newline rules.

## std/io

Small file helpers on top of `std/files`. Paths are relative to where the program runs, the same as `files`.

| Call | Returns | Notes |
|---|---|---|
| `is_file(path)` | bool | true when `path` is a file; a missing path and a folder are false |
| `copy(from, to)` | none | copy the text of one file onto another; `from` must be a file and `to` is created or replaced |
| `write_lines(path, lines)` | none | each string as its own line, with a newline after every one; an empty list writes an empty file |
## std/result

A value that is either a success or a failure, so a caller can pass the failure on without `try` / `catch`. `ok(value)` holds a value. `err(message)` holds a string. `kind` is `"ok"` or `"err"`.

| Call | Returns | Notes |
|---|---|---|
| `ok(value)` | map | a success holding `value` |
| `err(message)` | map | a failure; `message` must be a string |
| `is_ok(r)` | bool | true for a result from `ok` |
| `is_err(r)` | bool | true for a result from `err` |
| `unwrap(r)` | any | the value of an ok result; an err result fails with its message |
| `unwrap_or(r, fallback)` | any | the value of an ok result, or `fallback` when it is an err |
| `try_call(f)` | map | `ok(f())` when `f` returns, or `err` of the message when `f` fails; `f` is called with no arguments |
## std/graphics

Needs a host built with `-DRELIC_SDL=ON`, or for compiled programs a C
runtime built with `-DRELIC_C_SDL=ON` and a program built with
`relic_add_program(name file GRAPHICS)`. Both give the same results and errors.
`available()` is `false` otherwise; every other call then fails with a rebuild
message.

Colors are 0 to 255 per channel. One window at a time.

### Window

| Call | Args | Returns | Errors |
|---|---|---|---|
| `available()` | | bool | |
| `open(w, h, title)` | int, int, string | none | size must be > 0; title must be string |
| `close()` | | none | |
| `size()` | | `[w, h]` | no window open; in pixels |
| `present()` | | none | no window |
| `quit_requested()` | | bool | no window; also pumps events |
| `wait(ms)` | number | none | |
| `title()` / `set_title(s)` | string | string / none | no window; title must be a string |
| `window_size()` | | `[w, h]` | no window; in window units, the ones mouse positions use |
| `set_window_size(w, h)` | ints > 0 | none | no window; size must be > 0 |
| `scale()` | | float | no window; pixels per window unit, `size()[0] / window_size()[0]` |
| `fullscreen()` / `set_fullscreen(on)` | bool | bool / none | no window; `on` must be true or false; the system can refuse |

`set_window_size` and `set_fullscreen` change the drawing area, and the change
comes back as a `resize` event like one the user makes.

High-DPI screens (1.0.12, Daniel's pick A): windows open in high-DPI mode and
the renderer is scaled by `scale()`, so every drawing call, clip rectangle and
mouse position stays in window units and programs need no change. Shapes and
the built-in font are drawn at full resolution. TrueType fonts are opened at
`size * scale()` pixels, so text is sharp, and `font_size` gives window units
(rounded up). Images and canvases are drawn at their normal size in window
units, so on a high-DPI screen they are stretched; a canvas is drawn into one
unit per texel. `scale()` follows the window when it is resized or moves to a
screen with another scale (checked on every input call and `present`), and
fonts are opened again at the new size when that happens. On Windows Relic
asks SDL for DPI scaling, so window sizes are in scaled units there too.

### Cursor

| Call | Args | Returns | Errors |
|---|---|---|---|
| `set_cursor(name)` | string | bool | no window; unknown name. `false` when the system cannot show that shape (the headless dummy driver never can) |
| `show_cursor(on)` | bool | none | no window |
| `cursor_visible()` | | bool | no window |

Cursor names: `arrow`, `text`, `wait`, `crosshair`, `hand`, `move`, `no`,
`resize_ew`, `resize_ns`, `resize_nwse`, `resize_nesw`.

### Frames

| Call | Args | Returns | Errors |
|---|---|---|---|
| `set_vsync(on)` | bool | bool | no window; `true` when the renderer took it |
| `vsync()` | | bool | no window |
| `ticks()` | | int | no window; whole milliseconds since `open` |
| `frame_time()` | | float | no window; seconds between the last two presents, 0.0 before two |
| `present_capped(fps)` | number > 0 | none | no window; `present()` that first waits so frames come no faster than `fps` a second |

In a program that has opened a window and has its own `draw()`:

```
while not graphics.quit_requested()
    let dt = graphics.frame_time()   # move things by speed * dt
    draw()
    graphics.present_capped(60)
```

`std/time` has a frame timer too (`timer`, `tick`, `limit`) that works without
a window.

### Drawing

| Call | Args | Returns | Errors |
|---|---|---|---|
| `clear(r, g, b)` | 3 channels | none | no window; channel 0..255 |
| `rect(x, y, w, h, r, g, b)` | ints + channels | none | |
| `rect_alpha(x, y, w, h, r, g, b, a)` | same + alpha 0..255 | none | blends over what is there |
| `pixel(x, y, r, g, b)` | | none | |
| `line(x1, y1, x2, y2, r, g, b)` | | none | |
| `outline(x, y, w, h, r, g, b)` | | none | rectangle border |
| `clip(x, y, w, h)` | | none | draw only inside; `w`/`h` <= 0 clears |
| `unclip()` | | none | same as `clip(0,0,0,0)` |

### Text

| Call | Args | Returns | Errors |
|---|---|---|---|
| `text(x, y, s, r, g, b)` | | none | built-in 8x12 ASCII; other chars draw as `?` |
| `text_scaled(x, y, s, scale, r, g, b)` | scale >= 1 | none | each glyph is `8*scale` wide, `12*scale` tall |
| `has_fonts()` | | bool | true when built with SDL2_ttf |
| `load_font(path, size)` | string, int >= 1 (window units) | font id (int) | needs fonts; bad path |
| `font_text(font, x, y, s, r, g, b)` | | none | UTF-8; needs fonts |
| `font_size(font, s)` | | `[w, h]` in window units | needs fonts |

### Images and canvas

| Call | Args | Returns | Errors |
|---|---|---|---|
| `has_png()` | | bool | true when built with SDL2_image |
| `load_image(path)` | string | image id (int) | open window first; BMP always; PNG/JPG need `has_png()` |
| `image(id, x, y)` | | none | draws at full size |
| `image_width(id)` / `image_height(id)` | | int | |
| `canvas(w, h)` | ints > 0 | image id | paint target |
| `draw_to(c)` | id or `none` | none | `none` returns drawing to the window |

While `draw_to(c)` is active, every draw call (including `clear`) goes to that
canvas only, not the window. `clear` fills the whole canvas.

```
use std/graphics
graphics.open(160, 120, "canvas")
let c = graphics.canvas(64, 64)
graphics.draw_to(c)
graphics.clear(20, 20, 40)
graphics.rect(8, 8, 48, 48, 200, 80, 40)
graphics.draw_to(none)
graphics.clear(0, 0, 0)
graphics.image(c, 10, 10)   # stamp the canvas onto the window
graphics.present()
graphics.close()
```

### Polling input

| Call | Args | Returns | Errors |
|---|---|---|---|
| `key_down(name)` | string | bool | unknown key name |
| `next_key()` | | string or `none` | next pressed key since last call |
| `mouse_x()` / `mouse_y()` | | int | **window pixel** coords (0,0 is the top-left of the client area) |
| `mouse_down(button)` | 1 left, 2 middle, 3 right | bool | |

### Events

`next_event()` gives the oldest event map or `none`. Each map has `type`
plus the fields below.

| `type` | Fields |
|---|---|
| `key_down` / `key_up` | `key` (string), `repeat` (bool), `shift` `ctrl` `alt` `gui` (bool; `gui` is Cmd on macOS and the Windows key elsewhere, since 1.0.40) |
| `text` | `text` (UTF-8 string; use this for typing into a box) |
| `mouse_down` / `mouse_up` | `button` (1/2/3), `x`, `y`, `clicks` (x/y are window pixels) |
| `mouse_move` | `x`, `y`, `dx`, `dy` (window pixels) |
| `wheel` | `dx`, `dy` (`dy` > 0 scrolls up) |
| `resize` | `width`, `height` |
| `quit` | (no extra fields) |

`click` is **not** an event type. It is a `simulate` kind that queues a
`mouse_down` then a `mouse_up` (left button, `clicks` 1). Real events always
use `mouse_down` / `mouse_up`.

### simulate

`simulate(kind, a, b)` queues a fake event. Needs an open window. Pass `none`
for an unused arg.

| kind | a | b | Event(s) queued |
|---|---|---|---|
| `"key"` | key name | `none` or mods | one `key_down` only (**does not** also queue `text`) |
| `"keyup"` | key name | `none` or mods | one `key_up` |
| `"text"` | string | `none` | one `text` (use this for typing into a box; pair with `"key"` if you also need the key event) |
| `"click"` | x | y | `mouse_down` then `mouse_up` (left) |
| `"mousedown"` | x | y | one `mouse_down` (left, `clicks` 1) |
| `"mouseup"` | x | y | one `mouse_up` (left, `clicks` 1) |
| `"move"` | x | y | one `mouse_move` (`dx` and `dy` are 0) |
| `"wheel"` | dx | dy | one `wheel` |
| `"resize"` | width | height | one `resize` |
| `"quit"` | `none` | `none` | one `quit` (and `quit_requested()` becomes true) |

Mods for `"key"` / `"keyup"`: `"shift"`, `"ctrl"`, `"alt"`, `"gui"`, or join with `+`
(`"ctrl+shift"`). They set the matching bools on the event. Unknown kind or
key name fails.

### Key names

Any name `SDL_GetKeyFromName` accepts works (case-insensitive). Unknown names
fail with `unknown key name`. Common ones:

| Name | Key |
|---|---|
| `"a"` .. `"z"` | letters |
| `"0"` .. `"9"` | digits |
| `"space"` | space |
| `"return"` | Enter |
| `"escape"` | Esc |
| `"backspace"` | Backspace |
| `"tab"` | Tab |
| `"left"` `"right"` `"up"` `"down"` | arrows |
| `"lshift"` `"rshift"` | Shift |
| `"lctrl"` `"rctrl"` | Ctrl |
| `"lalt"` `"ralt"` | Alt |
| `"f1"` .. `"f12"` | function keys |

`key_down("left")` polls the held state. Event `key` fields use the same
names. Prefer `text` events for typed characters (shift, layout, Unicode).
A simulated `"key"` does **not** produce a `text` event; call `simulate("text", ...)` too when testing typing.

### Clipboard

| Call | Args | Returns |
|---|---|---|
| `copy(s)` | string | none |
| `clipboard()` | | string |

Uses the system clipboard while a window is open; otherwise keeps text inside
this process (so tests work headless).

### Running headless / testing GUI apps

Build with SDL, then run with a fake display:

```
cmake -S . -B build-sdl -DRELIC_SDL=ON
cmake --build build-sdl
SDL_VIDEODRIVER=dummy ./build-sdl/relic your_app.relic
```

`open` still works. There is no visible window. Drive input with `simulate`,
read it with `next_event`, and assert on your app state (see the
`examples/mini_desktop/` language example and `tests/sdl/gfx_events.relic`).

`ctest --test-dir build-sdl` sets `SDL_VIDEODRIVER=dummy` for the graphics
tests automatically.

A compiled program works the same way. Configure with `-DRELIC_C_SDL=ON`,
build it with `relic_add_program(name file GRAPHICS)`, and run it with `SDL_VIDEODRIVER=dummy`.

Window drag and resize inside a Relic desktop (like M0N0LITH-2) are built from `mouse_down`,
`mouse_move` and `mouse_up`; the host window itself sends `resize`.
