# std/lists

Build, search and reorder lists. `use std/lists`, then `lists.sum(...)`.

A string passed as `xs` is read as its characters. A map is read as its keys. Anything else fails with the function's name: `lists.sum(): xs must be a list, got int`.

## std/lists

### Adding and counting

`sum` adds the numbers, from 0. `product` multiplies them, and an empty list is 1. `mean` is the sum divided by the count. `median` is the middle item once sorted, or the mean of the two middle items (a float) when the count is even. `count` is how many items are `==` the one you ask about. `1` and `1.0` match.

`sum([1, 2, 3, 4])` → `10`

`sum([])` → `0`

`product([2, 3, 4])` → `24`

`product([])` → `1`

`mean([1, 2, 3, 4])` → `2.5`

`median([3, 1, 2])` → `2`

`median([4, 1, 3, 2])` → `2.5`

`count([1, 1.0, 2], 1)` → `2`

`index_of` is the first index, or `-1`. `contains` is that index being at least 0.

`index_of([1, 2, 3], 1.0)` → `0`

`index_of([1, 2], 9)` → `-1`

`contains([1, 2], 1.0)` → `true`

`min` and `max` use `<`. `last` is the final item. An empty list is an error for `min`, `max`, `mean` and `last`.

`min([3, 1, 2])` → `1`

`max(["b", "a", "c"])` → `"c"`

`last([1, 2, 3])` → `3`

Programs: [sum.relic](../../examples/ref/lists/sum.relic), [mean.relic](../../examples/ref/lists/mean.relic), [product.relic](../../examples/ref/lists/product.relic), [min.relic](../../examples/ref/lists/min.relic), [max.relic](../../examples/ref/lists/max.relic), [last.relic](../../examples/ref/lists/last.relic).

### Cuts and order

`take` keeps the first n items. `drop` skips them. `chunk` cuts into pieces of n, and the last piece may be short. `windows` is every run of n items. `rotate` moves the first n items to the end. A negative n goes the other way. `reverse` returns a new list. `unique` keeps the first of each item. `sort` returns a new sorted list. `flatten` joins one level. `zip` pairs items until the shorter list ends. `copy` is a shallow copy.

`take([1, 2, 3, 4], 2)` → `[1, 2]`

`drop([1, 2, 3, 4], 2)` → `[3, 4]`

`chunk([1, 2, 3, 4, 5], 2)` → `[[1, 2], [3, 4], [5]]`

`windows([1, 2, 3, 4], 2)` → `[[1, 2], [2, 3], [3, 4]]`

`windows([1], 2)` → `[]`

`rotate([1, 2, 3, 4], 1)` → `[2, 3, 4, 1]`

`rotate([1, 2, 3, 4], -1)` → `[4, 1, 2, 3]`

`reverse([1, 2, 3])` → `[3, 2, 1]`

`unique([1, 2, 1, 3, 2])` → `[1, 2, 3]`

`sort([3, 1, 2, 1])` → `[1, 1, 2, 3]`

`sort(["b", "a", "c"])` → `["a", "b", "c"]`

`flatten([[1, [2]], 3])` → `[1, [2], 3]`

`zip([1, 2, 3], ["a", "b"])` → `[[1, "a"], [2, "b"]]`

`bisect` works on a list that is already sorted. It says where an item would go: the index of the first item that is not smaller, so before equal ones. It is a binary search, so a long list costs a handful of compares.

`bisect([1, 3, 3, 5], 3)` → `1`

`bisect([1, 3, 3, 5], 4)` → `3`

`bisect(["apple", "fig", "pear"], "kiwi")` → `2`

`insert_sorted` returns a new sorted list with the item added after any equal ones, so adding items one at a time keeps ties in the order they came, as `sort` does.

`insert_sorted([1, 3, 5], 4)` → `[1, 3, 4, 5]`

`union`, `intersect` and `difference` treat two lists as sets. The result has no item twice and keeps the order items first came in, `a` before `b`. Items match by `==`, so `1` and `1.0` are one item and the first is kept.

`union([1, 2, 2], [3, 2])` → `[1, 2, 3]`

`intersect([1, 2, 3, 2], [2, 3, 5])` → `[2, 3]`

`difference(["a", "b", "a"], ["b"])` → `["a"]`

`copy` does not share the list. [copy.relic](../../examples/ref/lists/copy.relic) appends to the copy and prints `[1, 2]` then `[1, 2, 3]`.

### Calls that take a function

`map(xs, f)` builds `[f(x), ...]`. `filter(xs, keep)` keeps items where `keep(x)` is true. `reduce(xs, f, start)` is `f(f(start, first), next)`. `scan(xs, f, start)` gives every one of those steps in a list, so its last item is what `reduce` returns and an empty list gives `[]`. `any` and `all` stop at the first item that decides. An empty list is false for `any` and true for `all`. `find` returns the item or `none`. `find_index` returns the index or `-1`. `take_while` keeps items from the front while `test(x)` is true and stops at the first false one. `drop_while` returns the rest, from that item on. `partition` returns `[yes, no]`. `group_by` and `count_by` key the items, and `unique_by` keeps the first item for each key. The key must be a string. `min_by` and `max_by` pick the item whose key is smallest or largest, the first of a tie. `sum_by` adds `f(x)`. `sort_by(xs, less)` is stable: `less(a, b)` says whether `a` belongs before `b`.

[map.relic](../../examples/ref/lists/map.relic) prints `[2, 4, 6]`. [filter.relic](../../examples/ref/lists/filter.relic) prints `[2, 4]`. [reduce.relic](../../examples/ref/lists/reduce.relic) prints `10` and then `10` for an empty list started at 10. [partition.relic](../../examples/ref/lists/partition.relic) prints `[[2, 4], [1, 3, 5]]`. [group_by.relic](../../examples/ref/lists/group_by.relic) prints `{a: ["ant", "asp"], b: ["bee"], c: ["cow"]}`. [sort_by.relic](../../examples/ref/lists/sort_by.relic) prints `["a", "d", "cc", "bbb"]`.

`scan([1, 2, 3], lists.fun_add, 0)` → `[1, 3, 6]`

`take_while([[1, 2], [2, 1]], lists.is_sorted)` → `[[1, 2]]`

`drop_while([[1, 2], [2, 1]], lists.is_sorted)` → `[[2, 1]]`

`unique_by([1, "a", 1.5], type)` → `[1, "a", 1.5]`

`reject([[], [1], []], lists.is_empty)` → `[[1]]`

`count_if([[], [1], []], lists.is_empty)` → `2`

`flat_map([[1], [2, 3]], lists.copy)` → `[1, 2, 3]`

`find_indices([[], [1], []], lists.is_empty)` → `[0, 2]`

`none_match([[], [1]], lists.is_empty)` → `false`

`fun_add` and `natural` are helpers behind `sum` and `sort`. They are not part of the call list above.

### enumerate

`enumerate(xs)` makes `[index, item]` pairs from 0. A string is its characters.

`enumerate([10, 20])` → `[[0, 10], [1, 20]]`

`enumerate([])` → `[]`

### concat

`concat(parts)` joins a list of lists into one, in order. An item that is not a list is an error.

`concat([[1, 2], [], [3]])` → `[1, 2, 3]`

`concat([])` → `[]`

### intersperse

`intersperse(xs, sep)` puts `sep` between the items, not before the first or after the last.

`intersperse([1, 2, 3], 0)` → `[1, 0, 2, 0, 3]`

`intersperse([1], 0)` → `[1]`

### compact

`compact(xs)` drops `none` and keeps `false`, `0` and `""`.

`compact([1, none, false, 0, ""])` → `[1, false, 0, ""]`

### reject

`reject(xs, test)` is the items `test(x)` is not true for, in order. It is the opposite of `filter`.

### find_last

`find_last(xs, test)` is the last item `test(x)` is true for, or `none`. `test` is called on every item.

### count_if

`count_if(xs, test)` is how many items `test(x)` is true for. An empty list is 0.

### without

`without(xs, item)` is a new list with every item `==` `item` removed, so `1` and `1.0` both go. `xs` is unchanged.

`without([1, 1.0, 2, 1], 1)` → `[2]`

`without([1, 2], 9)` → `[1, 2]`

### dedupe

`dedupe(xs)` drops items that are `==` the one just before them. A later copy that is not next to the first stays.

`dedupe([1, 1.0, 2, 2, 1])` → `[1, 2, 1]`

`dedupe([])` → `[]`

### split_at

`split_at(xs, n)` returns `[the first n items, the rest]`. `n` past the end takes everything and leaves the rest empty.

`split_at([1, 2, 3, 4], 2)` → `[[1, 2], [3, 4]]`

`split_at([1], 5)` → `[[1], []]`

### take_last

`take_last(xs, n)` is the last `n` items, or all of them when there are fewer.

`take_last([1, 2, 3, 4], 2)` → `[3, 4]`

`take_last([1, 2], 9)` → `[1, 2]`

### drop_last

`drop_last(xs, n)` is the items with the last `n` dropped, or `[]` when `n` is at least the length.

`drop_last([1, 2, 3, 4], 2)` → `[1, 2]`

`drop_last([1], 3)` → `[]`

### flat_map

`flat_map(xs, f)` calls `f(x)` for each item and joins the lists it returns. `f` must give a list.

### first

`first(xs)` is the first item. An empty list is an error. A string gives its first character, and a map its first key.

`first([10, 20, 30])` → `10`

`first("ab")` → `"a"`

Program: [first.relic](../../examples/ref/lists/first.relic).

### second

`second(xs)` is the second item. A list with fewer than two items is an error. A string gives its second character, and a map its second key.

`second([10, 20, 30])` → `20`

`second("ab")` → `"b"`

Program: [second.relic](../../examples/ref/lists/second.relic).

### nth

`nth(xs, i)` is the item at 0-based index `i`. An index outside `0` to `len(xs) - 1` is an error. A string gives a character, and a map a key.

`nth([10, 20, 30], 2)` → `30`

`nth("ab", 1)` → `"b"`

Program: [nth.relic](../../examples/ref/lists/nth.relic).

### get

`get(xs, i, fallback)` is the item at 0-based index `i`, or `fallback` when `i` is not a whole number in range. A value that is not a list, string or map is still an error.

`get([10, 20, 30], 1, -1)` → `20`

`get([10, 20, 30], 9, -1)` → `-1`

Program: [get.relic](../../examples/ref/lists/get.relic).

### is_empty

`is_empty(xs)` is true when there are no items. A string and a map use the same rule as the other helpers.

`is_empty([])` → `true`

`is_empty([1])` → `false`

Program: [is_empty.relic](../../examples/ref/lists/is_empty.relic).

### is_sorted

`is_sorted(xs)` is true when each item is less than or equal to the one after it, in the same order as `sort()`. An empty or single-item list is sorted.

`is_sorted([1, 2, 2, 3])` → `true`

`is_sorted([1, 3, 2])` → `false`

Program: [is_sorted.relic](../../examples/ref/lists/is_sorted.relic).

### sort_desc

`sort_desc(xs)` is a new list with the items in the reverse of `sort()` order.

`sort_desc([3, 1, 2, 1])` → `[3, 2, 1, 1]`

Program: [sort_desc.relic](../../examples/ref/lists/sort_desc.relic).

### swap_at

`swap_at(xs, i, j)` is a new list with the items at `i` and `j` swapped. The original list is left as it is. Indexes use the same rule as `nth`.

`swap_at([1, 2, 3, 4], 0, 3)` → `[4, 2, 3, 1]`

Program: [swap_at.relic](../../examples/ref/lists/swap_at.relic).

### replace_at

`replace_at(xs, i, value)` is a new list with the item at `i` set to `value`. The original list is left as it is.

`replace_at([1, 2, 3], 1, 9)` → `[1, 9, 3]`

Program: [replace_at.relic](../../examples/ref/lists/replace_at.relic).

### removed_at

`removed_at(xs, i)` is a new list with the item at `i` left out. The original list is left as it is.

`removed_at([1, 2, 3, 4], 1)` → `[1, 3, 4]`

Program: [removed_at.relic](../../examples/ref/lists/removed_at.relic).

### prepend

`prepend(xs, x)` is a new list with `x` in front of the items of `xs`. The original list is left as it is.

`prepend([2, 3], 1)` → `[1, 2, 3]`

Program: [prepend.relic](../../examples/ref/lists/prepend.relic).

### filled

`filled(n, x)` is a list of `n` copies of `x`. `n` must be a whole number, 0 or more.

`filled(3, "a")` → `["a", "a", "a"]`

`filled(0, 1)` → `[]`

Program: [filled.relic](../../examples/ref/lists/filled.relic).

### repeat

`repeat(xs, n)` is a new list with the items of `xs` written end to end, `n` times. `n` must be a whole number, 0 or more.

`repeat([1, 2], 3)` → `[1, 2, 1, 2, 1, 2]`

`repeat([1], 0)` → `[]`

Program: [repeat.relic](../../examples/ref/lists/repeat.relic).

### indexes

`indexes(xs)` is the 0-based indexes, in order.

`indexes([10, 20, 30])` → `[0, 1, 2]`

`indexes([])` → `[]`

Program: [indexes.relic](../../examples/ref/lists/indexes.relic).

### find_indices

`find_indices(xs, test)` is the 0-based indexes of the items `test(x)` is true for, in order.

With `odd` a function that is true for odd numbers, `find_indices` on `[1, 2, 3, 4, 5]` gives `[0, 2, 4]`.

Program: [find_indices.relic](../../examples/ref/lists/find_indices.relic).

### none_match

`none_match(xs, test)` is true when `test(x)` is false for every item. An empty list is true, the same vacuous rule as `all()`.

With `odd` a function that is true for odd numbers, `none_match` on `[2, 4, 6]` is true, and on `[2, 3]` is false.

Program: [none_match.relic](../../examples/ref/lists/none_match.relic).

### zip_with

`zip_with(a, b, f)` is `f(x, y)` for each pair of items, as many as the shorter of `a` and `b` has, the same length rule as `zip()`.

With `add` a function that returns the sum of its two arguments, `zip_with` on `[1, 2, 3]` and `[10, 20]` gives `[11, 22]`.

Program: [zip_with.relic](../../examples/ref/lists/zip_with.relic).

### unzip

`unzip` splits a list of pairs into two lists: the first items and the second items. Each item must be a list of length 2. An empty list gives two empty lists.

`unzip([[1, 10], [2, 20], [3, 30]])` → `[[1, 2, 3], [10, 20, 30]]`

`unzip([])` → `[[], []]`

Program: [unzip.relic](../../examples/ref/lists/unzip.relic).

### transpose

`transpose(rows)` turns rows into columns. Every item must be a list, and all of them the same length. An empty list gives `[]`.

`transpose([[1, 2, 3], [4, 5, 6]])` → `[[1, 4], [2, 5], [3, 6]]`

Program: [transpose.relic](../../examples/ref/lists/transpose.relic).

### interleave

`interleave(a, b)` is one list taking items turn and turn about from `a` and `b`, then any leftover items from the longer list, in order.

`interleave([1, 2, 3], [10, 20])` → `[1, 10, 2, 20, 3]`

Program: [interleave.relic](../../examples/ref/lists/interleave.relic).

### stride

`stride(xs, step, start = 0)` is every `step`-th item, from `start`. `step` must be a whole number, 1 or more, and `start` a whole number, 0 or more.

`stride([0, 1, 2, 3, 4, 5], 2)` → `[0, 2, 4]`

`stride([0, 1, 2, 3, 4, 5], 2, 1)` → `[1, 3, 5]`

Program: [stride.relic](../../examples/ref/lists/stride.relic).

### pluck

`pluck(xs, key)` is the value of `key` from each map, in order. An item that is not a map is an error. A missing key is `none`.

`pluck([{name: "Ann", n: 1}, {name: "Bo"}], "n")` → `[1, none]`

Program: [pluck.relic](../../examples/ref/lists/pluck.relic).

### mode

`mode(xs)` is the item that appears most often. When two items have the same count, the one that appears first wins. An empty list is an error.

`mode([1, 2, 2, 3, 3, 3, 2])` → `2`

`mode([1, 2, 1, 2])` → `1`

Program: [mode.relic](../../examples/ref/lists/mode.relic).

### variance

`variance(xs)` is the population variance of the numbers: the mean of `(x - mean)^2`. An empty list is an error. An item that is not a number is an error, as with `sum`.

`variance([1, 1, 1])` → `0.0`

`variance([4])` → `0.0`

Program: [variance.relic](../../examples/ref/lists/variance.relic).

### stdev

`stdev(xs)` is the population standard deviation: the square root of `variance(xs)`. An empty list is an error.

`stdev([1, 1, 1])` → `0.0`

`stdev([0, 2])` → `1.0`

Program: [stdev.relic](../../examples/ref/lists/stdev.relic).

### differences

`differences(xs)` is each item minus the one before it, in order. A list of 0 or 1 items gives `[]`. Items must be numbers.

`differences([1, 4, 6, 13])` → `[3, 2, 7]`

`differences([5])` → `[]`

Program: [differences.relic](../../examples/ref/lists/differences.relic).

### running_max

`running_max(xs)` is, at each position, the greatest item from the start through that item. An empty list gives `[]`.

`running_max([3, 1, 4, 1, 5, 9, 2])` → `[3, 3, 4, 4, 5, 9, 9]`

Program: [running_max.relic](../../examples/ref/lists/running_max.relic).

### running_min

`running_min(xs)` is, at each position, the least item from the start through that item. An empty list gives `[]`.

`running_min([3, 1, 4, 1, 5, 9, 2])` → `[3, 1, 1, 1, 1, 1, 1]`

Program: [running_min.relic](../../examples/ref/lists/running_min.relic).

### argmin

`argmin(xs)` is the 0-based index of the first least item, using the same order as `min()`. An empty list is an error.

`argmin([3, 1, 4, 1, 5])` → `1`

Program: [argmin.relic](../../examples/ref/lists/argmin.relic).

### argmax

`argmax(xs)` is the 0-based index of the first greatest item, using the same order as `max()`. An empty list is an error.

`argmax([3, 1, 4, 1, 5])` → `4`

Program: [argmax.relic](../../examples/ref/lists/argmax.relic).

### starts_with

`starts_with(xs, prefix)` is true when the items of `xs` begin with the items of `prefix`. A prefix longer than `xs` is false. An empty prefix is true.

`starts_with([1, 2, 3, 4], [1, 2])` → `true`

`starts_with([1, 2], [1, 2, 3])` → `false`

Program: [starts_with.relic](../../examples/ref/lists/starts_with.relic).

### ends_with

`ends_with(xs, suffix)` is true when the items of `xs` end with the items of `suffix`. A suffix longer than `xs` is false. An empty suffix is true.

`ends_with([1, 2, 3, 4], [3, 4])` → `true`

`ends_with([1, 2], [1, 2, 3])` → `false`

Program: [ends_with.relic](../../examples/ref/lists/ends_with.relic).

### index_of_sub

`index_of_sub(xs, sub)` is the first 0-based index of the run `sub` inside `xs`, or `-1` when it is not there. An empty run is at `0`, the same rule as `strings.find` with an empty needle.

`index_of_sub([1, 2, 3, 2, 3, 4], [2, 3])` → `1`

`index_of_sub([1, 2, 3], [3, 4])` → `-1`

Program: [index_of_sub.relic](../../examples/ref/lists/index_of_sub.relic).

### symmetric_difference

`symmetric_difference(a, b)` is the items in one list but not the other. Items only in `a` come first, in the order they first appear, then items only in `b`. Duplicates are kept once.

`symmetric_difference([1, 2, 3], [3, 4, 5])` → `[1, 2, 4, 5]`

Program: [symmetric_difference.relic](../../examples/ref/lists/symmetric_difference.relic).

### is_subset

`is_subset(a, b)` is true when every item of `a` also appears in `b`. A duplicate in `a` does not need a second copy in `b`. An empty `a` is true.

`is_subset([1, 2], [1, 2, 3])` → `true`

`is_subset([1, 4], [1, 2, 3])` → `false`

Program: [is_subset.relic](../../examples/ref/lists/is_subset.relic).

### is_superset

`is_superset(a, b)` is true when every item of `b` also appears in `a`, the same membership rule as `is_subset`. An empty `b` is true.

`is_superset([1, 2, 3], [1, 2])` → `true`

`is_superset([1, 2, 3], [1, 4])` → `false`

Program: [is_superset.relic](../../examples/ref/lists/is_superset.relic).

### zip_longest

`zip_longest(a, b, fill)` pairs one item from each list in order, as many pairs as the longer list has. A missing item is `fill`, which defaults to `none`. `a` and `b` must be lists.

`zip_longest([1, 2], ["a"], 0)` → `[[1, "a"], [2, 0]]`

`zip_longest([], [])` → `[]`

Program: [zip_longest.relic](../../examples/ref/lists/zip_longest.relic).

### flatten_all

`flatten_all(xs)` is a list of the non-list items in `xs`, walking into nested lists in order. `xs` must be a list. Maps, strings and other values are kept as they are.

`flatten_all([1, [2, [3]], 4])` → `[1, 2, 3, 4]`

`flatten_all([])` → `[]`

Program: [flatten_all.relic](../../examples/ref/lists/flatten_all.relic).

### cartesian

`cartesian(xss)` is every tuple that takes one item from each list in `xss`, in order. `xss` must be a list of lists. An empty `xss` is `[[]]`. A list in `xss` that is empty makes the result empty.

`cartesian([[1, 2], ["a"]])` → `[[1, "a"], [2, "a"]]`

`cartesian([])` → `[[]]`

Program: [cartesian.relic](../../examples/ref/lists/cartesian.relic).

### combinations

`combinations(xs, k)` is every sublist of `k` items from `xs`, keeping the original order, in the order of rising index tuples. `xs` must be a list, and `k` an int, 0 or more. When `k` is greater than the length of `xs`, the result is the empty list. When `k` is 0, the result is a list holding one empty list.

`combinations([1, 2, 3], 2)` → `[[1, 2], [1, 3], [2, 3]]`

`combinations([1, 2], 5)` → `[]`

Program: [combinations.relic](../../examples/ref/lists/combinations.relic).

### is_disjoint

`is_disjoint(a, b)` is true when no item of `a` is `==` an item of `b`. `a` and `b` must be lists.

`is_disjoint([1, 2], [3, 4])` → `true`

`is_disjoint([1, 2], [2, 3])` → `false`

Program: [is_disjoint.relic](../../examples/ref/lists/is_disjoint.relic).

### split_by

`split_by(xs, sep)` is the runs of items in `xs` between items that are `==` `sep`, in order, the same shape `strings.split` has. `xs` must be a list. An empty `xs` is `[]`. A leading, trailing or repeated `sep` makes an empty run.

`split_by([1, 0, 2, 0, 3], 0)` → `[[1], [2], [3]]`

`split_by([0], 0)` → `[[], []]`

Program: [split_by.relic](../../examples/ref/lists/split_by.relic).

### union_all

`union_all(xss)` is the items that appear in any list in `xss`, first-seen order, compared with `==`. `xss` must be a list of lists. An empty `xss` is `[]`.

`union_all([[1, 2], [2, 3]])` → `[1, 2, 3]`

`union_all([])` → `[]`

Program: [union_all.relic](../../examples/ref/lists/union_all.relic).

### intersect_all

`intersect_all(xss)` is the items of the first list that appear in every later list, first-seen order, compared with `==`. `xss` must be a non-empty list of lists.

`intersect_all([[1, 2, 3], [2, 3, 4]])` → `[2, 3]`

Program: [intersect_all.relic](../../examples/ref/lists/intersect_all.relic).

### pad

`pad(xs, n, fill)` is a new list of length `n`: the items of `xs`, then `fill` as needed. If `xs` is already `n` long or longer, a copy of `xs` is returned. `fill` defaults to `none`. `xs` must be a list, and `n` an int, 0 or more.

`pad([1, 2], 4, 0)` → `[1, 2, 0, 0]`

`pad([1, 2, 3], 2, 0)` → `[1, 2, 3]`

Program: [pad.relic](../../examples/ref/lists/pad.relic).

### replace

`replace(xs, old, new)` is a new list like `xs`, with every item that is `==` `old` replaced by `new`. `xs` must be a list and is not changed.

`replace([1, 2, 1], 1, 9)` → `[9, 2, 9]`

`replace([1, 2], 3, 9)` → `[1, 2]`

Program: [replace.relic](../../examples/ref/lists/replace.relic).

### insert_at

`insert_at(xs, i, item)` is a new list like `xs` with `item` at index `i`. `i` must be an int from 0 to `len(xs)`. `i` of 0 is the front, and `i` of `len(xs)` is the end. `xs` is not changed.

`insert_at([1, 3], 1, 2)` → `[1, 2, 3]`

`insert_at([1, 2], 2, 3)` → `[1, 2, 3]`

Program: [insert_at.relic](../../examples/ref/lists/insert_at.relic).

### pairwise

`pairwise(xs)` is the adjacent pairs from `xs`, in order: each item with the next one. `xs` must be a list. A list shorter than 2 is `[]`.

`pairwise([1, 2, 3, 4])` → `[[1, 2], [2, 3], [3, 4]]`

`pairwise([1])` → `[]`

Program: [pairwise.relic](../../examples/ref/lists/pairwise.relic).

### repeat_each

`repeat_each(xs, n)` is a new list with each item of `xs` repeated `n` times, in the original order. `xs` must be a list, and `n` an int, 0 or more. `n` of 0 is the empty list.

`repeat_each([1, 2], 3)` → `[1, 1, 1, 2, 2, 2]`

`repeat_each([1, 2], 0)` → `[]`

Program: [repeat_each.relic](../../examples/ref/lists/repeat_each.relic).

### frequencies

`frequencies(xs)` is a list of `[item, count]` pairs for the distinct items of `xs`, in the order each item first appears, compared with `==`. `xs` must be a list.

`frequencies([1, 2, 1, 3, 2, 1])` → `[[1, 3], [2, 2], [3, 1]]`

`frequencies([])` → `[]`

Program: [frequencies.relic](../../examples/ref/lists/frequencies.relic).

### last_index_of

`last_index_of(xs, value)` is the last index where `xs` has an item `==` `value`, or `-1` when there is none. `xs` must be a list.

`last_index_of([1, 2, 1, 3], 1)` → `2`

`last_index_of([1, 2], 9)` → `-1`

Program: [last_index_of.relic](../../examples/ref/lists/last_index_of.relic).

### is_unique

`is_unique(xs)` is true when no two items of `xs` compare equal with `==`. `xs` must be a list. An empty list is unique.

`is_unique([1, 2, 3])` → `true`

`is_unique([1, 2, 1])` → `false`

Program: [is_unique.relic](../../examples/ref/lists/is_unique.relic).

### all_equal

`all_equal(xs)` is true when every item of `xs` compares equal with `==`. `xs` must be a list. An empty list, or a list of one item, is all equal.

`all_equal([1, 1, 1])` → `true`

`all_equal([1, 2])` → `false`

Program: [all_equal.relic](../../examples/ref/lists/all_equal.relic).

### run_lengths

`run_lengths(xs)` is a list of `[item, length]` pairs for each run of equal items in `xs`, in order, compared with `==`. `xs` must be a list.

`run_lengths([1, 1, 2, 2, 2, 1])` → `[[1, 2], [2, 3], [1, 1]]`

`run_lengths([])` → `[]`

Program: [run_lengths.relic](../../examples/ref/lists/run_lengths.relic).

### take_until

`take_until(xs, stop)` is the items of `xs` before the first item that is `==` `stop`, not including that item. If `stop` is not in `xs`, a copy of `xs` is returned. `xs` must be a list.

`take_until([1, 2, 3, 4], 3)` → `[1, 2]`

`take_until([1, 2], 9)` → `[1, 2]`

Program: [take_until.relic](../../examples/ref/lists/take_until.relic).

### drop_until

`drop_until(xs, start)` is the items of `xs` from the first item that is `==` `start`, including that item, through the end. If `start` is not in `xs`, the result is the empty list. `xs` must be a list.

`drop_until([1, 2, 3, 4], 3)` → `[3, 4]`

`drop_until([1, 2], 9)` → `[]`

Program: [drop_until.relic](../../examples/ref/lists/drop_until.relic).

### chunk_exact

`chunk_exact(xs, n)` is the items of `xs` in lists of `n`, dropping a leftover shorter tail. `xs` must be a list, and `n` an int, 1 or more. When `xs` is shorter than `n`, the result is the empty list.

`chunk_exact([1, 2, 3, 4, 5], 2)` → `[[1, 2], [3, 4]]`

`chunk_exact([1], 3)` → `[]`

Program: [chunk_exact.relic](../../examples/ref/lists/chunk_exact.relic).

### remove_first

`remove_first(xs, value)` is a new list like `xs` with the first item that is `==` `value` left out. If `value` is not in `xs`, a copy of `xs` is returned. `xs` must be a list and is not changed.

`remove_first([1, 2, 1, 3], 1)` → `[2, 1, 3]`

`remove_first([1, 2], 9)` → `[1, 2]`

Program: [remove_first.relic](../../examples/ref/lists/remove_first.relic).

### cycle_take

`cycle_take(xs, n)` is the first `n` items walking around `xs` from the start, over and over. `xs` must be a list, and `n` an int, 0 or more. `n` of 0 is the empty list. An empty `xs` with `n` greater than 0 is an error.

`cycle_take([1, 2], 5)` → `[1, 2, 1, 2, 1]`

`cycle_take([1, 2], 0)` → `[]`

Program: [cycle_take.relic](../../examples/ref/lists/cycle_take.relic).

### permutations

`permutations(xs)` is every ordering of `xs`, as a list of lists. Items are told apart by index, so a repeated value still appears in more than one place. `xs` must be a list. An empty `xs` is a list holding one empty list.

`permutations([1, 2])` → `[[1, 2], [2, 1]]`

`permutations([])` → `[[]]`

Program: [permutations.relic](../../examples/ref/lists/permutations.relic).
