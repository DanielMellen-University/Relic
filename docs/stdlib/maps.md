# std/maps

Look up, reshape and merge maps. `use std/maps`. Keys are strings. A value that is not a map fails with the function's name: `maps.values(): m must be a map, got int`.

## std/maps

### Reading

`values` and `items` follow the order the keys were added. `items` is a list of `[key, value]` pairs. `get` returns the fallback when the key is missing. `find_key` is the first key whose value `==` the one you ask about, or `none`. `has_value` is whether any value matches. `1` and `1.0` match.

`values({a: 1, b: 2, c: 3})` → `[1, 2, 3]`

`items({a: 1, b: 2})` → `[["a", 1], ["b", 2]]`

`get({a: 1}, "a", 0)` → `1`

`get({a: 1}, "z", 0)` → `0`

`find_key({a: 1, b: 2, c: 1}, 1)` → `"a"`

`find_key({a: 1}, 9)` → `none`

`has_value({a: 1, b: 2}, 2)` → `true`

`has_value({a: 1}, 1.0)` → `true`

`has_value({a: 1}, 3)` → `false`

### Building a new map

`merge(a, b)` copies both. `b` wins on a shared key. `from_items` is the reverse of `items`, and a later pair with the same key wins. `invert` swaps string values back to keys. Of two keys with one value, the later key wins. A value that is not a string is an error. `pick` copies the keys you name, in that order, and skips a missing key.

`merge({a: 1, b: 2}, {b: 9, c: 3})` → `{a: 1, b: 9, c: 3}`

`from_items([["a", 1], ["b", 2], ["a", 3]])` → `{a: 3, b: 2}`

`invert({a: "x", b: "y", c: "x"})` → `{x: "c", y: "b"}`

`pick({a: 1, b: 2, c: 3}, ["c", "a", "z"])` → `{c: 3, a: 1}`

### In place, and with a function

`drop(m, k)` removes `k` if it is there and returns true or false. The map changes. [drop.relic](../../examples/ref/maps/drop.relic) prints `true`, then `false`, then `{b: 2}`.

`map_values(m, f)` keeps the keys and sets each value to `f(value)`. [map_values.relic](../../examples/ref/maps/map_values.relic) prints `{a: 2, b: 4}`.

`filter(m, keep)` keeps entries where `keep(key, value)` is true. [filter.relic](../../examples/ref/maps/filter.relic) prints `{b: 3, c: 2}`.

`map_values({a: 1, b: 2}, str)` → `{a: "1", b: "2"}`

### with

`with(m, k, v)` is a new map with `k` set to `v`. An existing key stays where it is. `m` is unchanged.

`with({a: 1, b: 2}, "b", 9)` → `{a: 1, b: 9}`

`with({a: 1}, "c", 3)` → `{a: 1, c: 3}`

### without

`without(m, k)` is a new map without `k`. A missing key is not an error, and `m` is unchanged (`drop` removes the key from `m` itself).

`without({a: 1, b: 2, c: 3}, "b")` → `{a: 1, c: 3}`

`without({a: 1}, "z")` → `{a: 1}`

### omit

`omit(m, keys)` is a new map without every key in the list. A key that is not there is skipped.

`omit({a: 1, b: 2, c: 3}, ["c", "a", "z"])` → `{b: 2}`

### compact

`compact(m)` is a new map without the keys whose value is `none`. `false`, `0` and `""` stay.

`compact({a: 1, b: none, c: 0})` → `{a: 1, c: 0}`

### map_keys

`map_keys(m, f)` is a new map with each key put through `f`. `f` must give a string, and two keys must not land on one string.

### rename

`rename(m, old, new)` is a new map with `old` renamed to `new`, in the same place. `old` must be there, and `new` must not be, unless the two names are the same.

`rename({a: 1, b: 2}, "a", "z")` → `{z: 1, b: 2}`

### has_key

`has_key(m, k)` is true when `m` has the key `k`, even if the value is `none`.

`has_key({a: 1, b: none}, "b")` → `true`

`has_key({a: 1}, "z")` → `false`

Program: [has_key.relic](../../examples/ref/maps/has_key.relic).

### is_empty

`is_empty(m)` is true when `m` has no keys.

`is_empty({})` → `true`

`is_empty({a: 1})` → `false`

Program: [is_empty.relic](../../examples/ref/maps/is_empty.relic).

### defaults

`defaults(m, d)` is a new map with the keys of `m`, plus keys from `d` that `m` does not already have. A key already in `m` keeps `m`'s value, including when that value is `none`.

`defaults({a: 1}, {a: 9, b: 2})` → `{a: 1, b: 2}`

Program: [defaults.relic](../../examples/ref/maps/defaults.relic).

### from_keys

`from_keys(keys, value)` is a new map with each key in the list set to `value`. Each key must be a string.

`from_keys(["a", "b"], 0)` → `{a: 0, b: 0}`

`from_keys([], 1)` → `{}`

Program: [from_keys.relic](../../examples/ref/maps/from_keys.relic).

### increment

`increment(m, k, n = 1)` is a new map with the number at `k` increased by `n`. A missing key starts at 0. The original map is left as it is.

`increment({a: 1, b: 2}, "a")` → `{a: 2, b: 2}`

`increment({a: 1}, "c")` → `{a: 1, c: 1}`

Program: [increment.relic](../../examples/ref/maps/increment.relic).

### keys_sorted

`keys_sorted(m)` is the keys of `m`, in natural sort order, as a new list.

`keys_sorted({c: 1, a: 2, b: 3})` → `["a", "b", "c"]`

Program: [keys_sorted.relic](../../examples/ref/maps/keys_sorted.relic).

### filter_keys

`filter_keys(m, keep)` is a new map with the keys `keep(k)` is true for, in the original order. Values stay with their keys.

With `is_a` a function that is true for the keys `"a"` and `"c"`, `filter_keys` on `{a: 1, b: 2, c: 3}` gives `{a: 1, c: 3}`.

Program: [filter_keys.relic](../../examples/ref/maps/filter_keys.relic).

### invert_all

`invert_all(m)` is a new map from each string value to the list of keys that had it, in the original key order. A non-string value is an error.

`invert_all({a: "x", b: "y", c: "x"})` → `{x: ["a", "c"], y: ["b"]}`

Program: [invert_all.relic](../../examples/ref/maps/invert_all.relic).

### get_path

`get_path(m, path, fallback)` walks a list of string keys through nested maps. A missing key, or a value on the way that is not a map, gives `fallback`. An empty path returns `m` itself.

`get_path({user: {name: "Ann"}}, ["user", "name"], none)` → `"Ann"`

`get_path({user: {name: "Ann"}}, ["user", "age"], 0)` → `0`

Program: [get_path.relic](../../examples/ref/maps/get_path.relic).

### set_path

`set_path(m, path, value)` is a new nested map with `value` at a non-empty list of string keys. Maps along the path are copied, so the original is left as it is. A missing mid key becomes a new map. A mid value that is present and not a map is an error.

`set_path({user: {name: "Ann"}}, ["user", "age"], 3)` → `{user: {name: "Ann", age: 3}}`

Program: [set_path.relic](../../examples/ref/maps/set_path.relic).

### merge_all

`merge_all(ms)` is a new map with the keys of every map in `ms`, in order. A later map replaces an earlier key. `ms` must be a list of maps. An empty list is `{}`. The input maps are not changed.

`merge_all([{a: 1}, {a: 2, b: 3}])` → `{a: 2, b: 3}`

`merge_all([])` → `{}`

Program: [merge_all.relic](../../examples/ref/maps/merge_all.relic).

### update

`update(m, k, f)` is a new map like `m`, with `k` set to `f(m[k])`. `k` must already be in `m`. `f` must be a function of one argument. `m` is not changed.

Program: [update.relic](../../examples/ref/maps/update.relic).

### from_lists

`from_lists(keys, values)` is a new map from two lists of the same length. Each key must be a string. When a key is repeated, the later value wins.

`from_lists(["a", "b"], [1, 2])` → `{a: 1, b: 2}`

`from_lists([], [])` → `{}`

Program: [from_lists.relic](../../examples/ref/maps/from_lists.relic).

### deep_merge

`deep_merge(a, b)` is a new map with the keys of `a` and `b`. When both sides have a map at the same key, those maps are merged the same way. Any other value in `b` replaces the value in `a`. `a` and `b` must be maps and are not changed.

`deep_merge({a: {x: 1}}, {a: {y: 2}})` → `{a: {x: 1, y: 2}}`

Program: [deep_merge.relic](../../examples/ref/maps/deep_merge.relic).

### has_path

`has_path(m, path)` is true when every key in `path` is present, each mid value is a map, and the walk would return a value. `path` must be a list of strings. An empty path is true.

`has_path({a: {b: 1}}, ["a", "b"])` → `true`

`has_path({a: {b: 1}}, ["a", "c"])` → `false`

Program: [has_path.relic](../../examples/ref/maps/has_path.relic).

### values_sorted

`values_sorted(m)` is the values of `m` in rising order. `m` must be a map, and the values must be sortable with the same host sort `keys_sorted` uses.

`values_sorted({b: 2, a: 1, c: 0})` → `[0, 1, 2]`

`values_sorted({})` → `[]`

Program: [values_sorted.relic](../../examples/ref/maps/values_sorted.relic).

### has_all

`has_all(m, keys)` is true when `m` holds every key in `keys`. `m` must be a map, and `keys` a list of strings. An empty `keys` is true.

`has_all({a: 1, b: 2}, ["a", "b"])` → `true`

`has_all({a: 1, b: 2}, ["a", "c"])` → `false`

Program: [has_all.relic](../../examples/ref/maps/has_all.relic).

### has_any

`has_any(m, keys)` is true when `m` holds at least one key in `keys`. `m` must be a map, and `keys` a list of strings. An empty `keys` is false.

`has_any({a: 1, b: 2}, ["z", "b"])` → `true`

`has_any({a: 1, b: 2}, ["z"])` → `false`

Program: [has_any.relic](../../examples/ref/maps/has_any.relic).
