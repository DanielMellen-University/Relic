# std/csv

Comma-separated tables in and out, as RFC 4180 has them. `use std/csv`.

A field may be wrapped in double quotes. Inside them a quote is written twice, and the separator and line breaks are plain text. Lines end in LF or CRLF. `sep` is one character and defaults to `","`.

## std/csv

### Reading

`parse(text, sep)` gives the rows, each a list of strings. A line break after the last row adds no row. [parse.relic](../../examples/ref/csv/parse.relic) reads quoted fields.

`parse("a,b\n1,2\n")` → `[["a", "b"], ["1", "2"]]`

`parse("x;\"y;z\"", ";")` → `[["x", "y;z"]]`

`parse("")` → `[]`

`records(text, sep)` gives the rows after the first as maps keyed by the first row's names. Empty lines are skipped. Every row must have as many fields as the header. [records.relic](../../examples/ref/csv/records.relic) prints one line per person.

`records("name,age\nAda,36\n")` → `[{name: "Ada", age: "36"}]`

Bad text is an error with the line and column, such as `csv.parse(): line 1, column 2: a quote inside an unquoted field; quote the whole field and write the quote twice`.

### Writing

`write(rows, sep)` joins each row's fields with `sep` and ends every row with `"\n"`. Only fields that need quotes get them: ones holding `sep`, a quote, a CR or a LF, or starting or ending with a space. Numbers and bools are written as `str()` shows them, and `none` as an empty field. [write.relic](../../examples/ref/csv/write.relic) writes a small table and reads it back.

So `write([["a", "b,c"]])` is the text `a,"b,c"` and a line break.

### column

`column(rows, index)` is the values in one column, top to bottom. `index` counts from 0. A short row is an error.

`column([["a", "b"], ["c", "d"]], 1)` → `["b", "d"]`

### headers

`headers(text, sep)` is the first row, the names `records` would key by. `sep` defaults to `","`. An empty text has no header. A first row of name,age comes back as those two names.

`headers("a,b\nc,d")` → `["a", "b"]`

### write_records

`write_records(rows, names)` is the CSV text of a list of maps, with `names` as the header and the column order. Every record must hold each name. Extra keys are skipped.

Program: [write_records.relic](../../examples/ref/csv/write_records.relic).

### row_count

`row_count(rows)` is the number of rows in `rows`. `rows` must be a list. An empty list is 0.

`row_count([])` → `0`

`row_count([[1, 2], [3, 4]])` → `2`

Program: [row_count.relic](../../examples/ref/csv/row_count.relic).

### index_by

`index_by(rows, key)` is a map from the field named `key` in each record to that record. `rows` must be a list of maps, and `key` must be a string. Each record must hold `key`. The value is turned into a string with `str` so it can be a map key. When two rows share a key, the later row is kept.

`index_by([{id: "a", n: 1}, {id: "b", n: 2}], "id")` → `{a: {id: "a", n: 1}, b: {id: "b", n: 2}}`

Program: [index_by.relic](../../examples/ref/csv/index_by.relic).

### drop_column

`drop_column(rows, key)` is a new list of maps, each a copy of a row with the field named `key` removed when it is present. `rows` must be a list of maps. Rows that do not hold `key` are copied as they are.

`drop_column([{a: 1, b: 2}], "b")` → `[{a: 1}]`

Program: [drop_column.relic](../../examples/ref/csv/drop_column.relic).

### rename_column

`rename_column(rows, old, new)` is a new list of maps, each a copy of a row with the field `old` renamed to `new`. `rows` must be a list of maps. `old` and `new` must be different strings. Each row must hold `old` and must not already hold `new`.

`rename_column([{a: 1}], "a", "b")` → `[{b: 1}]`

Program: [rename_column.relic](../../examples/ref/csv/rename_column.relic).

### map_column

`map_column(rows, key, f)` is a new list of maps, each a copy of a row with the field named `key` replaced by `f` of its current value. `rows` must be a list of maps, `key` must be a string, and `f` must be a function of one argument. Each row must hold `key`.

`map_column([{n: 2}], "n", str)` → `[{n: "2"}]`

Program: [map_column.relic](../../examples/ref/csv/map_column.relic).

### select_columns

`select_columns(rows, keys)` is a new list of records with only the fields in `keys`, in that order. `rows` must be a list of maps, and `keys` a list of strings. Every row must hold every key.

`select_columns([{a: 1, b: 2}], ["b"])` → `[{b: 2}]`

Program: [select_columns.relic](../../examples/ref/csv/select_columns.relic).

### has_column

`has_column(rows, key)` is true when every row holds the field named `key`. `rows` must be a list of maps, and `key` a string. An empty list is true.

`has_column([{a: "1"}], "a")` → `true`

`has_column([{a: "1"}], "z")` → `false`

`has_column([], "a")` → `true`

Program: [has_column.relic](../../examples/ref/csv/has_column.relic).

### sort_by

`sort_by(rows, key)` is a new list of records sorted by the field named `key`, stably, rising with `<`. `rows` must be a list of maps, and `key` a string. Every row must hold `key`.

`sort_by([{n: 2}, {n: 1}], "n")` → `[{n: 1}, {n: 2}]`

Program: [sort_by.relic](../../examples/ref/csv/sort_by.relic).

### fill_column

`fill_column(rows, key, fallback)` is a new list of records with `key` set to `fallback` when a row has no such field. An existing field is left as it is. `rows` must be a list of maps, and `key` a string.

`fill_column([{n: "1"}, {}], "n", "0")` → `[{n: "1"}, {n: "0"}]`

Program: [fill_column.relic](../../examples/ref/csv/fill_column.relic).
