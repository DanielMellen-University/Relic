# std/result

A value that is either a success or a failure, so a caller can pass the failure on without `try` / `catch`. `ok(value)` holds a value. `err(message)` holds a string. `kind` is `"ok"` or `"err"`. `use std/result`.

## std/result


### ok

`ok(value)` is a success holding `value`. `value` may be anything, including `none`.

`ok(1)` → `{kind: "ok", value: 1}`

### err

`err(message)` is a failure. `message` must be a string, the same rule `fail` has.

`err("no")` → `{kind: "err", message: "no"}`

### is_ok

`is_ok(r)` is true for a result from `ok`.

`is_ok(result.ok(1))` → `true`

`is_ok(result.err("no"))` → `false`

### is_err

`is_err(r)` is true for a result from `err`.

`is_err(result.err("no"))` → `true`

`is_err(result.ok(1))` → `false`

### unwrap

`unwrap(r)` is the value of an ok result. An err result fails with its message.

`unwrap(result.ok(3))` → `3`

### unwrap_or

`unwrap_or(r, fallback)` is the value of an ok result, or `fallback` when it is an err.

`unwrap_or(result.err("no"), 9)` → `9`

`unwrap_or(result.ok(3), 9)` → `3`

### try_call

`try_call(f)` is `ok(f())` when `f` returns, or `err` of the message when `f` fails. `f` is called with no arguments.

### map

`map(r, f)` is `ok(f(r.value))` when `r` is ok. An err result is returned as it is, and `f` is not called. `f` must be a function of one argument.

Program: [map.relic](../../examples/ref/result/map.relic).

### map_err

`map_err(r, f)` is `err(f(r.message))` when `r` is an err. An ok result is returned as it is, and `f` is not called. `f` must return a string.

Program: [map_err.relic](../../examples/ref/result/map_err.relic).

### and_then

`and_then(r, f)` is `f(r.value)` when `r` is ok. `f` must return a result. An err input is returned as it is, and `f` is not called.

Program: [and_then.relic](../../examples/ref/result/and_then.relic).

### flatten

`flatten(r)` is the inner result when `r` is `ok` and `r.value` is itself a result. An err input is returned as it is. An ok value that is not a result is an error.

`flatten(result.ok(result.ok(3)))` → `{kind: "ok", value: 3}`

Program: [flatten.relic](../../examples/ref/result/flatten.relic).

### unwrap_or_else

`unwrap_or_else(r, f)` is the value of an ok result, or `f(r.message)` when it is an err. `f` must be a function of one argument.

Program: [unwrap_or_else.relic](../../examples/ref/result/unwrap_or_else.relic).

### from_maybe

`from_maybe(v, message)` is `ok(v)` when `v` is not `none`, or `err(message)` when it is. `0`, `false` and `""` are ok values.

`from_maybe(3, "no")` → `{kind: "ok", value: 3}`

`from_maybe(none, "no")` → `{kind: "err", message: "no"}`

Program: [from_maybe.relic](../../examples/ref/result/from_maybe.relic).

### to_maybe

`to_maybe(r)` is the value of an ok result, or `none` when it is an err. The err message is dropped.

`to_maybe(result.ok(3))` → `3`

`to_maybe(result.err("no"))` → `none`

Program: [to_maybe.relic](../../examples/ref/result/to_maybe.relic).

### collect

`collect(rs)` is `ok` of the values when every item is an ok result, or the first err. An empty list is `ok` of an empty list.

`collect([result.ok(1), result.ok(2)])` → `{kind: "ok", value: [1, 2]}`

Program: [collect.relic](../../examples/ref/result/collect.relic).

### first_ok

`first_ok(rs)` is the first ok result in the list, or the last err if every item is an err. An empty list is an err whose message is `result.first_ok(): empty`.

`first_ok([result.err("a"), result.ok(2)])` → `{kind: "ok", value: 2}`

Program: [first_ok.relic](../../examples/ref/result/first_ok.relic).

### unwrap_err

`unwrap_err(r)` is the message of an err result. An ok result fails as `result.unwrap_err(): ok result`.

`unwrap_err(result.err("nope"))` → `"nope"`

Program: [unwrap_err.relic](../../examples/ref/result/unwrap_err.relic).

### or_else

`or_else(r, f)` is `r` when `r` is ok. When `r` is err, `f(r.message)` is returned. `f` must be a function of one argument and must return a result.

Program: [or_else.relic](../../examples/ref/result/or_else.relic).

### is_ok_and

`is_ok_and(r, f)` is true when `r` is ok and `f(r.value)` is true. An err result is false, and `f` is not called. `f` must be a function of one argument. Only a true return from `f` counts.

`is_ok_and(ok(2), fun (n) = n > 0)` is true.

Program: [is_ok_and.relic](../../examples/ref/result/is_ok_and.relic).

### is_err_and

`is_err_and(r, f)` is true when `r` is err and `f(r.message)` is true. An ok result is false, and `f` is not called. `f` must be a function of one argument. Only a true return from `f` counts.

Program: [is_err_and.relic](../../examples/ref/result/is_err_and.relic).

### all_ok

`all_ok(rs)` is true when every item of `rs` is an ok result. `rs` must be a list of results. An empty list is true.

`all_ok([])` → `true`

`all_ok([result.ok(1), result.err("x")])` → `false`

Program: [all_ok.relic](../../examples/ref/result/all_ok.relic).

### partition

`partition(rs)` returns two lists: the ok results, then the err results, each in the same order they appeared. `rs` must be a list of results. An empty list is `[[], []]`.

`partition([])` → `[[], []]`

Program: [partition.relic](../../examples/ref/result/partition.relic).

### unwrap_err_or

`unwrap_err_or(r, fallback)` is the message of an err result, or `fallback` when `r` is ok. `r` must be a result.

`unwrap_err_or(result.err("no"), "x")` → `"no"`

`unwrap_err_or(result.ok(1), "x")` → `"x"`

Program: [unwrap_err_or.relic](../../examples/ref/result/unwrap_err_or.relic).
