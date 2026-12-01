# std/json

JSON in and out. `use std/json`. Objects become maps and keep key order. Arrays become lists. `null` is `none`. `true` and `false` stay bools.

## std/json

`encode(v)` writes one line, with no extra spaces. A float is written so that `decode` reads the same value back. `pretty(v)` is the same text with a 2-space indent.

`encode` fails on a function or a module, on inf or nan, and on a list or map that holds itself.

`encode([1, 2])` → `"[1,2]"`

`encode(none)` → `"null"`

`encode(true)` → `"true"`

[encode.relic](../../examples/ref/json/encode.relic) prints `{"a":1,"b":"x"}` and `[true,false,null]`.

[pretty.relic](../../examples/ref/json/pretty.relic) prints a map with a nested list, indented:

```
{
  "name": "Ada",
  "scores": [
    1,
    2
  ]
}
```

`decode(text)` reads JSON. A bad text fails with `json: ... at N`, and `N` is a character index. The text must be a string.

`decode("[1, 2]")` → `[1, 2]`

`decode("true")` → `true`

`decode("null")` → `none`

`decode(encode(v)) == v` for every value `encode` accepts. [decode.relic](../../examples/ref/json/decode.relic) decodes `[1, 2, true, null]` as `[1, 2, true, none]` and checks the round trip.

### at

`at(v, path)` walks a list of string keys and int indexes from the outside. A missing key or an index past the end is an error. An empty path gives `v` back.

`at({a: {b: 1}}, ["a", "b"])` → `1`

`at(5, [])` → `5`

### kind

`kind(v)` is the JSON kind of a value `encode` can write: `"null"`, `"bool"`, `"number"`, `"string"`, `"array"` or `"object"`.

`kind(none)` → `"null"`

`kind(false)` → `"bool"`

`kind(1.5)` → `"number"`

`kind([1])` → `"array"`

`kind({a: 1})` → `"object"`

### merge

`merge(a, b)` is a shallow merge of two JSON objects. Keys from `b` replace the same keys from `a`. Nested maps are replaced as a whole.

`merge({a: 1, b: 2}, {b: 3, c: 4})` → `{a: 1, b: 3, c: 4}`

Program: [merge.relic](../../examples/ref/json/merge.relic).

### at_or

`at_or(v, path, fallback)` is the value at the end of `path`, the same walk `at` uses, or `fallback` when a key is missing, an index is out of range, or a step needs a list or a map and the value is not one. An empty path gives `v` back. `path` must be a list.

`at_or({a: 1}, ["a"], 0)` → `1`

`at_or({a: 1}, ["b"], 0)` → `0`

Program: [at_or.relic](../../examples/ref/json/at_or.relic).

### has

`has(v, path)` is true when `at(v, path)` would return a value, and false when a key is missing, an index is out of range, or a step needs a list or a map and the value is not one. `path` must be a list. An empty path is true.

`has({a: 1}, ["a"])` → `true`

`has({a: 1}, ["b"])` → `false`

Program: [has.relic](../../examples/ref/json/has.relic).

### keys

`keys(v)` is the keys of a JSON object, in the order they stand in the map. `v` must be a map.

`keys({a: 1, b: 2})` → `["a", "b"]`

`keys({})` → `[]`

Program: [keys.relic](../../examples/ref/json/keys.relic).

### read

`read(path)` is the value `decode` would give for the text of the file at `path`. A missing file fails as `json.read(): cannot open` and the path. Invalid JSON fails the same way `decode` would.

Program: [read.relic](../../examples/ref/json/read.relic).

### write

`write(path, v)` writes `encode(v)` to the file at `path`, replacing the file if it exists.

Program: [write.relic](../../examples/ref/json/write.relic).

### write_pretty

`write_pretty(path, v)` writes `pretty(v)` to the file at `path`, replacing the file if it exists.

Program: [write_pretty.relic](../../examples/ref/json/write_pretty.relic).

### values

`values(v)` is the values of a JSON object, in the order of its keys. `v` must be a map.

`values({a: 1, b: 2})` → `[1, 2]`

`values({})` → `[]`

Program: [values.relic](../../examples/ref/json/values.relic).
