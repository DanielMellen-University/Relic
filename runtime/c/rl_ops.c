/* rl_ops.c: operators, indexing, fields, ranges, conditions and number
 * parsing. Messages match the host (src/interp/interp.cpp, op_*). */
#include "relic.h"
#include "rl_internal.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define S(v) ((rl_str *)(v).u.o)
#define L(v) ((rl_list *)(v).u.o)
#define M(v) ((rl_map *)(v).u.o)

static int is_num(rl_value v) { return v.k == RL_INT || v.k == RL_FLOAT; }
static double to_num(rl_value v) { return v.k == RL_INT ? (double)v.u.i : v.u.f; }

/* int overflow is an error, as on the host. */
static int add_ovf(long long x, long long y, long long *r) {
    if ((y > 0 && x > LLONG_MAX - y) || (y < 0 && x < LLONG_MIN - y)) return 1;
    *r = x + y;
    return 0;
}
static int sub_ovf(long long x, long long y, long long *r) {
    if ((y < 0 && x > LLONG_MAX + y) || (y > 0 && x < LLONG_MIN + y)) return 1;
    *r = x - y;
    return 0;
}
static int mul_ovf(long long x, long long y, long long *r) {
    if (x == 0 || y == 0) { *r = 0; return 0; }
    if (x == -1) { if (y == LLONG_MIN) return 1; *r = -y; return 0; }
    if (y == -1) { if (x == LLONG_MIN) return 1; *r = -x; return 0; }
    if (x > 0 ? (y > 0 ? x > LLONG_MAX / y : y < LLONG_MIN / x)
              : (y > 0 ? x < LLONG_MIN / y : x < LLONG_MAX / y)) return 1;
    *r = x * y;
    return 0;
}

static int math(rl_ctx *cx, char o, rl_value a, rl_value b, rl_value *out) {
    *out = rl_none();
    if (a.k == RL_INT && b.k == RL_INT) {
        long long x = a.u.i, y = b.u.i, r = 0;
        switch (o) {
            case '+': if (add_ovf(x, y, &r)) return rl_fail(cx, "int overflow"); *out = rl_int(r); return RL_OK;
            case '-': if (sub_ovf(x, y, &r)) return rl_fail(cx, "int overflow"); *out = rl_int(r); return RL_OK;
            case '*': if (mul_ovf(x, y, &r)) return rl_fail(cx, "int overflow"); *out = rl_int(r); return RL_OK;
            case '/':
                if (y == 0) return rl_fail(cx, "division by zero");
                *out = rl_float((double)x / (double)y);
                return RL_OK;
            default:
                if (y == 0) return rl_fail(cx, "division by zero");
                if (y == -1) { *out = rl_int(0); return RL_OK; }
                r = x % y;
                if (r != 0 && ((r < 0) != (y < 0))) r += y;  /* takes the sign of the divisor */
                *out = rl_int(r);
                return RL_OK;
        }
    } else {
        double x = to_num(a), y = to_num(b), r;
        switch (o) {
            case '+': *out = rl_float(x + y); return RL_OK;
            case '-': *out = rl_float(x - y); return RL_OK;
            case '*': *out = rl_float(x * y); return RL_OK;
            default: break;
        }
        if (y == 0) return rl_fail(cx, "division by zero");
        if (o == '/') { *out = rl_float(x / y); return RL_OK; }
        r = fmod(x, y);
        if (r != 0 && ((r < 0) != (y < 0))) r += y;
        /* A zero from fmod keeps the dividend's sign (-7.5 % 2.5 was -0.0).
           The remainder takes the sign of the divisor, zeros included. */
        else if (r == 0 && signbit(r) != signbit(y)) r = copysign(0.0, y);
        *out = rl_float(r);
        return RL_OK;
    }
}

static int mismatch(rl_ctx *cx, const char *verb, rl_value a, rl_value b) {
    return rl_fail(cx, "cannot %s %s and %s", verb, rl_a_type(a), rl_a_type(b));
}

int rl_add(rl_ctx *cx, rl_value a, rl_value b, rl_value *out) {
    *out = rl_none();
    if (is_num(a) && is_num(b)) return math(cx, '+', a, b, out);
    if (a.k == RL_STR && b.k == RL_STR) {
        {
            size_t n = S(a)->len + S(b)->len;
            char *p = (char *)malloc(n ? n : 1);
            if (!p) abort();
            memcpy(p, S(a)->data, S(a)->len);
            memcpy(p + S(a)->len, S(b)->data, S(b)->len);
            *out = rl_str_new(p, n);
            free(p);
        }
        return RL_OK;
    }
    if (a.k == RL_LIST && b.k == RL_LIST) {
        size_t i, na = L(a)->n, nb = L(b)->n;
        rl_value r = rl_list_new(na + nb);
        for (i = 0; i < na; ++i) rl_list_push(L(r), L(a)->items[i]);
        for (i = 0; i < nb; ++i) rl_list_push(L(r), L(b)->items[i]);
        *out = r;
        return RL_OK;
    }
    return mismatch(cx, "add", a, b);
}

int rl_add_to(rl_ctx *cx, rl_value *slot, rl_value b, rl_value *out) {
    rl_value a = *slot;
    if (a.k == RL_STR && b.k == RL_STR && a.u.o->rc == 1 && a.u.o != b.u.o) {
        rl_str *s = S(a);
        const rl_str *t = S(b);
        size_t n = s->len + t->len;
        if (n > s->cap) {
            size_t cap = s->cap * 2;
            if (cap < n) cap = n;
            s = (rl_str *)realloc(s, sizeof(rl_str) + cap);
            if (!s) abort();
            s->cap = cap;
            slot->u.o = &s->h;
        }
        /* The count goes on unless t starts with a continuation byte, which
         * could join the last character; marks are built again when asked. */
        if (s->chars != (size_t)-1) {
            if (t->len && ((unsigned char)t->data[0] & 0xC0) == 0x80) {
                s->chars = (size_t)-1;
            } else if (t->chars != (size_t)-1) {
                s->chars += t->chars;
            } else {
                size_t i = 0;
                while (i < t->len) { i += rl_utf8_char_size(t->data, t->len, i); ++s->chars; }
            }
        }
        free(s->marks);
        s->marks = NULL;
        memcpy(s->data + s->len, t->data, t->len);
        s->len = n;
        s->data[n] = 0;
        *out = rl_retain(*slot);
        return RL_OK;
    }
    return rl_add(cx, a, b, out);
}

int rl_sub(rl_ctx *cx, rl_value a, rl_value b, rl_value *out) {
    if (!is_num(a) || !is_num(b)) { *out = rl_none(); return mismatch(cx, "subtract", a, b); }
    return math(cx, '-', a, b, out);
}
int rl_mul(rl_ctx *cx, rl_value a, rl_value b, rl_value *out) {
    if (!is_num(a) || !is_num(b)) { *out = rl_none(); return mismatch(cx, "multiply", a, b); }
    return math(cx, '*', a, b, out);
}
int rl_div(rl_ctx *cx, rl_value a, rl_value b, rl_value *out) {
    if (!is_num(a) || !is_num(b)) { *out = rl_none(); return mismatch(cx, "divide", a, b); }
    return math(cx, '/', a, b, out);
}
int rl_mod(rl_ctx *cx, rl_value a, rl_value b, rl_value *out) {
    if (!is_num(a) || !is_num(b)) { *out = rl_none(); return mismatch(cx, "divide", a, b); }
    return math(cx, '%', a, b, out);
}

int rl_neg(rl_ctx *cx, rl_value v, rl_value *out) {
    *out = rl_none();
    if (v.k == RL_INT) {
        long long r;
        if (sub_ovf(0, v.u.i, &r)) return rl_fail(cx, "int overflow");
        *out = rl_int(r);
        return RL_OK;
    }
    if (v.k != RL_FLOAT) return rl_fail(cx, "cannot negate %s", rl_a_type(v));
    *out = rl_float(-v.u.f);
    return RL_OK;
}

int rl_not(rl_ctx *cx, rl_value v, rl_value *out) {
    *out = rl_none();
    if (v.k != RL_BOOL) return rl_fail(cx, "'not' needs true or false, got %s", rl_type_name(v));
    *out = rl_bool(!v.u.b);
    return RL_OK;
}

static int bytes_cmp(const rl_str *x, const rl_str *y) {
    size_t n = x->len < y->len ? x->len : y->len;
    int c = memcmp(x->data, y->data, n);
    if (c) return c < 0 ? -1 : 1;
    return x->len < y->len ? -1 : (x->len > y->len ? 1 : 0);
}

int rl_compare(rl_ctx *cx, const char *op, rl_value a, rl_value b, rl_value *out) {
    int c;
    *out = rl_none();
    if (a.k == RL_INT && b.k == RL_INT) c = a.u.i < b.u.i ? -1 : (a.u.i > b.u.i ? 1 : 0);
    else if (is_num(a) && is_num(b)) {
        /* IEEE ordered compares. NaN is unordered, so < <= > >= are all
         * false, including an int next to a float. A three-way result would
         * treat NaN as equal and make <= and >= true. */
        double x = to_num(a), y = to_num(b);
        int r = op[0] == '<' ? (op[1] == '=' ? x <= y : x < y)
                             : (op[1] == '=' ? x >= y : x > y);
        *out = rl_bool(r);
        return RL_OK;
    } else if (a.k == RL_STR && b.k == RL_STR) c = bytes_cmp(S(a), S(b));
    else return mismatch(cx, "compare", a, b);
    if (op[0] == '<') *out = rl_bool(op[1] == '=' ? c <= 0 : c < 0);
    else *out = rl_bool(op[1] == '=' ? c >= 0 : c > 0);
    return RL_OK;
}

static int contains(const rl_str *hay, const rl_str *needle) {
    size_t i;
    if (needle->len == 0) return 1;
    if (needle->len > hay->len) return 0;
    for (i = 0; i + needle->len <= hay->len; ++i)
        if (memcmp(hay->data + i, needle->data, needle->len) == 0) return 1;
    return 0;
}

int rl_in(rl_ctx *cx, rl_value a, rl_value b, rl_value *out) {
    size_t i;
    *out = rl_none();
    if (b.k == RL_LIST) {
        for (i = 0; i < L(b)->n; ++i)
            if (rl_equal(a, L(b)->items[i])) { *out = rl_bool(1); return RL_OK; }
        *out = rl_bool(0);
        return RL_OK;
    }
    if (b.k == RL_MAP) {
        if (a.k != RL_STR) return rl_fail(cx, "map keys must be strings, got %s", rl_type_name(a));
        *out = rl_bool(rl_map_get(M(b), S(a)->data, S(a)->len) != NULL);
        return RL_OK;
    }
    if (b.k == RL_STR) {
        if (a.k != RL_STR) return rl_fail(cx, "can only look for a string inside a string");
        *out = rl_bool(contains(S(b), S(a)));
        return RL_OK;
    }
    return rl_fail(cx, "cannot look inside %s", rl_a_type(b));
}

/* A number as a whole-number index, or an error. */
static int whole(rl_ctx *cx, rl_value v, const char *what, long long *r) {
    *r = 0;
    if (v.k == RL_INT) { *r = v.u.i; return RL_OK; }
    if (v.k != RL_FLOAT) return rl_fail(cx, "%s must be a number, got %s", what, rl_type_name(v));
    if (v.u.f != floor(v.u.f) || fabs(v.u.f) > 9e15) return rl_fail(cx, "%s must be a whole number", what);
    *r = (long long)v.u.f;
    return RL_OK;
}

static int slot(rl_ctx *cx, rl_value idx, size_t size, const char *what, size_t *at) {
    long long i = 0;
    *at = 0;
    if (whole(cx, idx, what, &i)) return RL_ERR;
    if (i < 0 || (unsigned long long)i >= size)
        return rl_fail(cx, "%s %lld is out of range (size %lu)", what, i, (unsigned long)size);
    *at = (size_t)i;
    return RL_OK;
}

/* " (did you mean 'x'?)" for a close key, like op_suggest on the host. */
static size_t edit_distance(const char *a, size_t n, const char *b, size_t m) {
    size_t *row = (size_t *)malloc((m + 1) * sizeof *row), i, j, r;
    if (!row) abort();
    for (j = 0; j <= m; ++j) row[j] = j;
    for (i = 1; i <= n; ++i) {
        size_t prev = row[0];
        row[0] = i;
        for (j = 1; j <= m; ++j) {
            size_t cur = row[j];
            size_t best = prev + (a[i - 1] == b[j - 1] ? 0 : 1);
            if (row[j] + 1 < best) best = row[j] + 1;
            if (row[j - 1] + 1 < best) best = row[j - 1] + 1;
            row[j] = best;
            prev = cur;
        }
    }
    r = row[m];
    free(row);
    return r;
}

static int no_key(rl_ctx *cx, rl_map *m, const char *k, size_t len) {
    size_t i, limit = len >= 5 ? 2 : 1, best_d = limit + 1;
    const rl_str *pick = NULL;
    for (i = 0; i < m->used; ++i) {
        const rl_str *c = m->keys[i];
        size_t d, lo;
        if (!c) continue;
        lo = c->len < len ? len - c->len : c->len - len;
        if (c->len == 0 || (c->len == len && memcmp(c->data, k, len) == 0)) continue;
        if (strncmp(c->data, "host_", 5) == 0 && strncmp(k, "host_", 5) != 0) continue;
        if (lo > limit) continue;
        d = edit_distance(k, len, c->data, c->len);
        if (d >= len || d > limit) continue;
        if (d < best_d || (d == best_d && strcmp(c->data, pick->data) < 0)) { best_d = d; pick = c; }
    }
    if (pick) {   /* the key may hold NUL bytes, so it goes in by length */
        size_t n = strlen(pick->data) + 32;
        char *after = (char *)malloc(n);
        int r;
        if (!after) abort();
        snprintf(after, n, "' (did you mean '%s'?)", pick->data);
        r = rl_fail_wrap(cx, "map has no key '", k, len, after);
        free(after);
        return r;
    }
    return rl_fail_wrap(cx, "map has no key '", k, len, "'");
}

/* op_suggest on the host: the closest name within a small edit distance. */
static const char *suggest(const char *k, size_t len, const char *best, size_t *best_d, const char *c) {
    size_t d, clen = strlen(c), lo = clen < len ? len - clen : clen - len, limit = len >= 5 ? 2 : 1;
    if (clen == 0 || (clen == len && memcmp(c, k, len) == 0)) return best;
    if (strncmp(c, "host_", 5) == 0 && strncmp(k, "host_", 5) != 0) return best;
    if (lo > limit) return best;
    d = edit_distance(k, len, c, clen);
    if (d >= len || d > limit) return best;
    if (d < *best_d || (d == *best_d && strcmp(c, best) < 0)) { *best_d = d; return c; }
    return best;
}

/* Parenthetical for an undefined name, or NULL. Keep in step with kNames. */
static const char *name_note(const char *name) {
    if (strcmp(name, "null") == 0) return "none is the empty value, not 'null'";
    if (strcmp(name, "None") == 0) return "the empty value is written 'none'";
    if (strcmp(name, "undefined") == 0) return "an unset value is 'none'";
    if (strcmp(name, "True") == 0) return "the boolean is written 'true'";
    if (strcmp(name, "False") == 0) return "the boolean is written 'false'";
    if (strcmp(name, "length") == 0) return "the length of a value is len(value)";
    if (strcmp(name, "echo") == 0) return "printing is print(...)";
    if (strcmp(name, "continue") == 0) return "the loop keyword is 'next', not 'continue'";
    if (strcmp(name, "foreach") == 0) return "loops are written 'for name in list'";
    if (strcmp(name, "nil") == 0) return "the empty value is 'none', not 'nil'";
    if (strcmp(name, "finally") == 0) return "Relic has no finally; put that code after try and catch";
    if (strcmp(name, "Infinity") == 0) return "an infinite float is float('inf')";
    if (strcmp(name, "nan") == 0) return "a non-number is float('nan')";
    if (strcmp(name, "NaN") == 0) return "a non-number is float('nan')";
    if (strcmp(name, "PI") == 0) return "pi is math.pi, from std/math";
    if (strcmp(name, "pi") == 0) return "pi is math.pi, from std/math";
    if (strcmp(name, "open") == 0) return "read or write a file with std/files";
    if (strcmp(name, "prompt") == 0) return "read a line with os.prompt, from std/os";
    if (strcmp(name, "math") == 0) return "math functions are in std/math";
    if (strcmp(name, "json") == 0) return "parse and write text with std/json";
    if (strcmp(name, "sort") == 0) return "sort a list with lists.sort, from std/lists";
    if (strcmp(name, "reduce") == 0) return "reduce is lists.reduce, from std/lists";
    if (strcmp(name, "filter") == 0) return "filter is lists.filter, from std/lists";
    if (strcmp(name, "pass") == 0) return "Relic has no pass; leave the block empty";
    if (strcmp(name, "include") == 0) return "modules are loaded with 'use', not 'include'";
    if (strcmp(name, "require") == 0) return "modules are loaded with 'use', not 'require'";
    if (strcmp(name, "lambda") == 0) return "a function is written 'fun name() = ...'";
    if (strcmp(name, "throw") == 0) return "raise an error with fail(message)";
    if (strcmp(name, "raise") == 0) return "raise an error with fail(message)";
    if (strcmp(name, "quit") == 0) return "leave with os.exit(code), from std/os";
    if (strcmp(name, "exit") == 0) return "leave with os.exit(code), from std/os";
    if (strcmp(name, "push") == 0) return "add an item with append(list, item)";
    if (strcmp(name, "cls") == 0) return "Relic has no cls; pass the value as a parameter";
    if (strcmp(name, "super") == 0) return "Relic has no super; pass the outer value as a parameter";
    if (strcmp(name, "this") == 0) return "Relic has no this; pass the value as a parameter";
    if (strcmp(name, "self") == 0) return "Relic has no self; pass the value as a parameter";
    if (strcmp(name, "sizeof") == 0) return "the length of a value is len(value)";
    if (strcmp(name, "size") == 0) return "the length of a value is len(value)";
    if (strcmp(name, "console") == 0) return "printing is print(...)";
    if (strcmp(name, "cout") == 0) return "printing is print(...)";
    if (strcmp(name, "puts") == 0) return "printing is print(...)";
    if (strcmp(name, "Nil") == 0) return "the empty value is 'none', not 'Nil'";
    if (strcmp(name, "nullptr") == 0) return "the empty value is 'none', not 'nullptr'";
    if (strcmp(name, "Null") == 0) return "the empty value is 'none', not 'Null'";
    if (strcmp(name, "NULL") == 0) return "the empty value is 'none', not 'NULL'";
    if (strcmp(name, "sqrt") == 0) return "sqrt is math.sqrt, from std/math";
    if (strcmp(name, "abs") == 0) return "abs is math.abs, from std/math";
    if (strcmp(name, "round") == 0) return "round is math.round, from std/math";
    if (strcmp(name, "upper") == 0) return "upper is strings.upper, from std/strings";
    if (strcmp(name, "lower") == 0) return "lower is strings.lower, from std/strings";
    if (strcmp(name, "split") == 0) return "split is strings.split, from std/strings";
    if (strcmp(name, "join") == 0) return "join is strings.join, from std/strings";
    if (strcmp(name, "map") == 0) return "map is lists.map, from std/lists";
    if (strcmp(name, "zip") == 0) return "zip is lists.zip, from std/lists";
    if (strcmp(name, "range") == 0) return "a range is written a..b, as in for i in 0..n";
    if (strcmp(name, "Math") == 0) return "math functions are in std/math";
    if (strcmp(name, "JSON") == 0) return "parse and write text with std/json";
    if (strcmp(name, "parseInt") == 0) return "turn text into a number with num(text)";
    if (strcmp(name, "toString") == 0) return "turn a value into text with str(value)";
    if (strcmp(name, "String") == 0) return "turn a value into text with str(value)";
    if (strcmp(name, "isinstance") == 0) return "the type of a value is type(value)";
    if (strcmp(name, "min") == 0) return "min is math.min for two numbers, or lists.min for a list";
    if (strcmp(name, "max") == 0) return "max is math.max for two numbers, or lists.max for a list";
    if (strcmp(name, "end") == 0) return "blocks end where the indentation does; delete 'end'";
    if (strcmp(name, "sorted") == 0) return "sorted is lists.sort, from std/lists, which gives a new list";
    if (strcmp(name, "reversed") == 0) return "reversed is lists.reverse for a list, or strings.reverse for text";
    if (strcmp(name, "enumerate") == 0) return "enumerate is lists.enumerate, from std/lists";
    if (strcmp(name, "ceil") == 0) return "ceil is math.ceil, from std/math";
    if (strcmp(name, "trim") == 0) return "trim is strings.trim, from std/strings";
    if (strcmp(name, "replace") == 0) return "replace is strings.replace, from std/strings";
    if (strcmp(name, "contains") == 0) return "test for an item or a part of text with 'x in value'";
    if (strcmp(name, "includes") == 0) return "test for an item or a part of text with 'x in value'";
    if (strcmp(name, "indexOf") == 0) return "indexOf is lists.index_of for a list, or strings.find for text";
    if (strcmp(name, "startsWith") == 0) return "startsWith is strings.starts_with, from std/strings";
    if (strcmp(name, "endsWith") == 0) return "endsWith is strings.ends_with, from std/strings";
    if (strcmp(name, "toUpperCase") == 0) return "toUpperCase is strings.upper, from std/strings";
    if (strcmp(name, "toLowerCase") == 0) return "toLowerCase is strings.lower, from std/strings";
    if (strcmp(name, "parseFloat") == 0) return "turn text into a number with num(text) or float(text)";
    if (strcmp(name, "Object") == 0) return "a map is written with braces around key: value pairs";
    if (strcmp(name, "Array") == 0) return "a list is written with square brackets around the items";
    if (strcmp(name, "dict") == 0) return "a map is written with braces around key: value pairs";
    if (strcmp(name, "random") == 0) return "random numbers are in std/random; add 'use std/random' first";
    if (strcmp(name, "strings") == 0) return "text helpers are in std/strings; add 'use std/strings' first";
    if (strcmp(name, "lists") == 0) return "list helpers are in std/lists; add 'use std/lists' first";
    if (strcmp(name, "time") == 0) return "clocks and dates are in std/time; add 'use std/time' first";
    if (strcmp(name, "substring") == 0) return "part of a text is slice(text, start, end)";
    if (strcmp(name, "forEach") == 0) return "loops are written 'for name in list'";
    if (strcmp(name, "values") == 0) return "values is maps.values, from std/maps";
    if (strcmp(name, "items") == 0) return "items is maps.items, from std/maps";
    if (strcmp(name, "unshift") == 0) return "put an item at the front with insert(list, 0, item)";
    if (strcmp(name, "isdigit") == 0) return "isdigit is strings.is_digits, from std/strings";
    if (strcmp(name, "hasOwnProperty") == 0) return "test for a key with 'key in map'";
    if (strcmp(name, "shift") == 0) return "take the first item with remove(list, 0)";
    if (strcmp(name, "eval") == 0) return "Relic has no eval";
    if (strcmp(name, "set") == 0) return "Relic has no set type; use a list, or a map of keys";
    if (strcmp(name, "sleep") == 0) return "sleep is time.sleep, from std/time";
    if (strcmp(name, "getenv") == 0) return "environment variables are os.env, from std/os";
    if (strcmp(name, "isNaN") == 0) return "isNaN is math.is_nan, from std/math";
    if (strcmp(name, "unwrap") == 0) return "unwrap is result.unwrap, from std/result";
    if (strcmp(name, "flatten") == 0) return "flatten is lists.flatten, from std/lists";
    if (strcmp(name, "median") == 0) return "median is lists.median, from std/lists";
    if (strcmp(name, "padStart") == 0) return "padStart is strings.pad_left, from std/strings";
    if (strcmp(name, "startswith") == 0) return "startswith is strings.starts_with, from std/strings";
    if (strcmp(name, "basename") == 0) return "basename is paths.base, from std/paths";
    if (strcmp(name, "loads") == 0) return "parse JSON with json.decode, from std/json";
    if (strcmp(name, "dumps") == 0) return "write JSON with json.encode, from std/json";
    if (strcmp(name, "read_file") == 0) return "read a file with files.read, from std/files";
    if (strcmp(name, "listdir") == 0) return "list a folder with files.list, from std/files";
    if (strcmp(name, "mkdir") == 0) return "mkdir is files.make_dir, from std/files";
    if (strcmp(name, "getcwd") == 0) return "getcwd is os.cwd, from std/os";
    if (strcmp(name, "files") == 0) return "file helpers are in std/files; add 'use std/files' first";
    if (strcmp(name, "maps") == 0) return "map helpers are in std/maps; add 'use std/maps' first";
    if (strcmp(name, "paths") == 0) return "path helpers are in std/paths; add 'use std/paths' first";
    if (strcmp(name, "graphics") == 0) return "drawing helpers are in std/graphics; add 'use std/graphics' first";
    if (strcmp(name, "result") == 0) return "ok and err helpers are in std/result; add 'use std/result' first";
    if (strcmp(name, "vfs") == 0) return "a virtual file tree is in std/vfs; add 'use std/vfs' first";
    if (strcmp(name, "hasattr") == 0) return "test for a key with 'key in map'";
    if (strcmp(name, "panic") == 0) return "raise an error with fail(message)";
    if (strcmp(name, "isFinite") == 0) return "isFinite is math.is_finite, from std/math";
    if (strcmp(name, "raw_input") == 0) return "read a line with os.prompt, from std/os";
    if (strcmp(name, "capitalize") == 0) return "capitalize is strings.capitalize, from std/strings";
    if (strcmp(name, "factorial") == 0) return "factorial is math.factorial, from std/math";
    if (strcmp(name, "product") == 0) return "product is lists.product, from std/lists";
    if (strcmp(name, "unique") == 0) return "unique is lists.unique, from std/lists";
    if (strcmp(name, "concat") == 0) return "concat is lists.concat, from std/lists";
    if (strcmp(name, "encode") == 0) return "encode is json.encode, from std/json";
    if (strcmp(name, "decode") == 0) return "decode is json.decode, from std/json";
    if (strcmp(name, "now") == 0) return "now is time.now, from std/time";
    if (strcmp(name, "clock") == 0) return "clock is time.clock, from std/time";
    if (strcmp(name, "os") == 0) return "process and environment helpers are in std/os; add 'use std/os' first";
    if (strcmp(name, "csv") == 0) return "CSV helpers are in std/csv; add 'use std/csv' first";
    if (strcmp(name, "io") == 0) return "file copy and line helpers are in std/io; add 'use std/io' first";
    if (strcmp(name, "all") == 0) return "all is lists.all, from std/lists";
    if (strcmp(name, "any") == 0) return "any is lists.any, from std/lists";
    if (strcmp(name, "log") == 0) return "log is math.log, from std/math";
    if (strcmp(name, "sin") == 0) return "sin is math.sin, from std/math";
    if (strcmp(name, "cos") == 0) return "cos is math.cos, from std/math";
    if (strcmp(name, "exp") == 0) return "exp is math.exp, from std/math";
    if (strcmp(name, "sys") == 0) return "process and environment helpers are in std/os; add 'use std/os' first";
    if (strcmp(name, "hex") == 0) return "hex is math.hex, from std/math";
    if (strcmp(name, "clamp") == 0) return "clamp is math.clamp, from std/math";
    if (strcmp(name, "lcm") == 0) return "lcm is math.lcm, from std/math";
    if (strcmp(name, "lerp") == 0) return "lerp is math.lerp, from std/math";
    if (strcmp(name, "hypot") == 0) return "hypot is math.hypot, from std/math";
    if (strcmp(name, "radians") == 0) return "radians is math.radians, from std/math";
    if (strcmp(name, "degrees") == 0) return "degrees is math.degrees, from std/math";
    if (strcmp(name, "is_prime") == 0) return "is_prime is math.is_prime, from std/math";
    if (strcmp(name, "log10") == 0) return "log10 is math.log10, from std/math";
    if (strcmp(name, "getattr") == 0) return "read a key with map[key], or maps.get(map, key)";
    if (strcmp(name, "endswith") == 0) return "endswith is strings.ends_with, from std/strings";
    if (strcmp(name, "isalnum") == 0) return "isalnum is strings.is_alnum, from std/strings";
    if (strcmp(name, "isalpha") == 0) return "isalpha is strings.is_alpha, from std/strings";
    if (strcmp(name, "isspace") == 0) return "isspace is strings.is_space, from std/strings";
    if (strcmp(name, "lstrip") == 0) return "lstrip is strings.trim_start, from std/strings";
    if (strcmp(name, "rstrip") == 0) return "rstrip is strings.trim_end, from std/strings";
    if (strcmp(name, "dirname") == 0) return "dirname is paths.dir, from std/paths";
    if (strcmp(name, "splitext") == 0) return "splitext is paths.split_ext, from std/paths";
    if (strcmp(name, "joinpath") == 0) return "join paths with paths.join, from std/paths";
    if (strcmp(name, "exists") == 0) return "exists is files.exists, from std/files";
    if (strcmp(name, "copy") == 0) return "copy is lists.copy for a list, or io.copy for a file";
    if (strcmp(name, "today") == 0) return "clocks and dates are in std/time; add 'use std/time' first";
    if (strcmp(name, "environ") == 0) return "environment variables are os.env, from std/os";
    if (strcmp(name, "padEnd") == 0) return "padEnd is strings.pad_right, from std/strings";
    if (strcmp(name, "findIndex") == 0) return "findIndex is lists.find_index, from std/lists";
    if (strcmp(name, "lastIndexOf") == 0) return "lastIndexOf is strings.find_last, from std/strings";
    if (strcmp(name, "charAt") == 0) return "a character is slice(text, i, i + 1)";
    if (strcmp(name, "substr") == 0) return "part of a text is slice(text, start, end)";
    if (strcmp(name, "Exception") == 0) return "raise an error with fail(message)";
    if (strcmp(name, "new") == 0) return "Relic has no new; call a function to make a value";
    if (strcmp(name, "delete") == 0) return "remove a list item with remove(list, index), or a map key with remove(map, key)";
    if (strcmp(name, "yield") == 0) return "Relic has no generators";
    if (strcmp(name, "async") == 0) return "Relic has no async";
    return NULL;
}

int rl_fail_undefined(rl_ctx *cx, const char *name, int n, const char *const *names, const rl_value *const *slots) {
    size_t len = strlen(name), best_d = (size_t)-1, i, nb = rl_builtin_count();
    const char *best = NULL;
    const char *note;
    int j;
    for (j = 0; j < n; ++j)
        if (!slots[j] || slots[j]->k != RL_UNSET) best = suggest(name, len, best, &best_d, names[j]);
    for (i = 0; i < nb; ++i) best = suggest(name, len, best, &best_d, rl_builtin_at(i)->name);
    if (best) return rl_fail(cx, "'%s' is not defined (did you mean '%s'?)", name, best);
    note = name_note(name);
    if (note) return rl_fail(cx, "'%s' is not defined (%s)", name, note);
    return rl_fail(cx, "'%s' is not defined", name);
}

/* Index and key errors point at the index (operand 2), as on the host. */
static int at_index(rl_ctx *cx) { cx->err_arg = 2; return RL_ERR; }

int rl_index(rl_ctx *cx, rl_value obj, rl_value idx, rl_value *out) {
    *out = rl_none();
    if (obj.k == RL_LIST) {
        size_t at = 0;
        if (slot(cx, idx, L(obj)->n, "list index", &at)) return at_index(cx);
        *out = rl_retain(L(obj)->items[at]);
        return RL_OK;
    }
    if (obj.k == RL_STR) {
        rl_str *s = S(obj);
        long long i;
        size_t at = 0;
        if (whole(cx, idx, "string index", &i)) return at_index(cx);
        /* Reject before narrowing to size_t: a large index can wrap to a
         * valid character offset on a 32-bit target. */
        at = i < 0 || (unsigned long long)i >= s->len ? s->len : rl_str_offset(s, (size_t)i);
        if (at >= s->len) {
            size_t dummy;
            slot(cx, idx, rl_str_chars(s), "string index", &dummy);
            return at_index(cx);
        }
        *out = rl_str_new(s->data + at, rl_utf8_char_size(s->data, s->len, at));
        return RL_OK;
    }
    if (obj.k == RL_MAP) {
        rl_value *v;
        if (idx.k != RL_STR) { rl_fail(cx, "map keys must be strings, got %s", rl_type_name(idx)); return at_index(cx); }
        v = rl_map_get(M(obj), S(idx)->data, S(idx)->len);
        if (!v) { no_key(cx, M(obj), S(idx)->data, S(idx)->len); return at_index(cx); }
        *out = rl_retain(*v);
        return RL_OK;
    }
    return rl_fail(cx, "cannot index %s", rl_a_type(obj));
}

int rl_set_index(rl_ctx *cx, rl_value obj, rl_value idx, rl_value v) {
    if (obj.k == RL_LIST) {
        size_t at = 0;
        rl_value old;
        if (slot(cx, idx, L(obj)->n, "list index", &at)) return at_index(cx);
        old = L(obj)->items[at];
        L(obj)->items[at] = rl_retain(v);
        rl_release(old);
        return RL_OK;
    }
    if (obj.k == RL_MAP) {
        if (idx.k != RL_STR) { rl_fail(cx, "map keys must be strings, got %s", rl_type_name(idx)); return at_index(cx); }
        rl_map_set(M(obj), S(idx), v);
        return RL_OK;
    }
    return rl_fail(cx, "cannot set an index on %s", rl_a_type(obj));
}

/* Keep in step with method_spell in src/interp/interp.cpp and selfhost/interp.relic. */
static const struct { const char *type; const char *name; const char *spell; } kMethods[] = {
    {"list", "append", "append"},
    {"list", "pop", "pop"},
    {"list", "insert", "insert"},
    {"list", "remove", "remove"},
    {"list", "slice", "slice"},
    {"list", "len", "len"},
    {"list", "map", "lists.map"},
    {"list", "filter", "lists.filter"},
    {"list", "reduce", "lists.reduce"},
    {"list", "sum", "lists.sum"},
    {"list", "index_of", "lists.index_of"},
    {"list", "contains", "lists.contains"},
    {"list", "unique", "lists.unique"},
    {"list", "any", "lists.any"},
    {"list", "all", "lists.all"},
    {"list", "flatten", "lists.flatten"},
    {"list", "zip", "lists.zip"},
    {"list", "count", "lists.count"},
    {"list", "chunk", "lists.chunk"},
    {"list", "find", "lists.find"},
    {"list", "find_index", "lists.find_index"},
    {"list", "take", "lists.take"},
    {"list", "drop", "lists.drop"},
    {"list", "partition", "lists.partition"},
    {"list", "product", "lists.product"},
    {"list", "group_by", "lists.group_by"},
    {"list", "count_by", "lists.count_by"},
    {"list", "min", "lists.min"},
    {"list", "max", "lists.max"},
    {"list", "min_by", "lists.min_by"},
    {"list", "max_by", "lists.max_by"},
    {"list", "last", "lists.last"},
    {"list", "windows", "lists.windows"},
    {"list", "mean", "lists.mean"},
    {"list", "rotate", "lists.rotate"},
    {"list", "sum_by", "lists.sum_by"},
    {"list", "reverse", "lists.reverse"},
    {"list", "copy", "lists.copy"},
    {"list", "sort_by", "lists.sort_by"},
    {"list", "sort", "lists.sort"},
    {"list", "join", "strings.join"},
    {"list", "from_items", "maps.from_items"},
    {"list", "median", "lists.median"},
    {"list", "scan", "lists.scan"},
    {"list", "union", "lists.union"},
    {"list", "intersect", "lists.intersect"},
    {"list", "difference", "lists.difference"},
    {"list", "take_while", "lists.take_while"},
    {"list", "drop_while", "lists.drop_while"},
    {"list", "unique_by", "lists.unique_by"},
    {"list", "bisect", "lists.bisect"},
    {"list", "insert_sorted", "lists.insert_sorted"},
    {"list", "enumerate", "lists.enumerate"},
    {"list", "concat", "lists.concat"},
    {"list", "intersperse", "lists.intersperse"},
    {"list", "compact", "lists.compact"},
    {"list", "reject", "lists.reject"},
    {"list", "find_last", "lists.find_last"},
    {"list", "count_if", "lists.count_if"},
    {"list", "without", "lists.without"},
    {"list", "dedupe", "lists.dedupe"},
    {"list", "split_at", "lists.split_at"},
    {"list", "take_last", "lists.take_last"},
    {"list", "drop_last", "lists.drop_last"},
    {"list", "flat_map", "lists.flat_map"},
    {"map", "keys", "keys"},
    {"map", "remove", "remove"},
    {"map", "len", "len"},
    {"map", "values", "maps.values"},
    {"map", "items", "maps.items"},
    {"map", "get", "maps.get"},
    {"map", "merge", "maps.merge"},
    {"map", "drop", "maps.drop"},
    {"map", "invert", "maps.invert"},
    {"map", "map_values", "maps.map_values"},
    {"map", "filter", "maps.filter"},
    {"map", "pick", "maps.pick"},
    {"map", "find_key", "maps.find_key"},
    {"map", "has_value", "maps.has_value"},
    {"map", "with", "maps.with"},
    {"map", "without", "maps.without"},
    {"map", "omit", "maps.omit"},
    {"map", "compact", "maps.compact"},
    {"map", "map_keys", "maps.map_keys"},
    {"map", "rename", "maps.rename"},
    {"string", "slice", "slice"},
    {"string", "len", "len"},
    {"string", "ord", "ord"},
    {"string", "find", "strings.find"},
    {"string", "contains", "strings.contains"},
    {"string", "starts_with", "strings.starts_with"},
    {"string", "ends_with", "strings.ends_with"},
    {"string", "upper", "strings.upper"},
    {"string", "lower", "strings.lower"},
    {"string", "is_space", "strings.is_space"},
    {"string", "is_digits", "strings.is_digits"},
    {"string", "is_alpha", "strings.is_alpha"},
    {"string", "remove_prefix", "strings.remove_prefix"},
    {"string", "remove_suffix", "strings.remove_suffix"},
    {"string", "words", "strings.words"},
    {"string", "trim", "strings.trim"},
    {"string", "trim_start", "strings.trim_start"},
    {"string", "trim_end", "strings.trim_end"},
    {"string", "split", "strings.split"},
    {"string", "replace", "strings.replace"},
    {"string", "count", "strings.count"},
    {"string", "find_last", "strings.find_last"},
    {"string", "reverse", "strings.reverse"},
    {"string", "lines", "strings.lines"},
    {"string", "repeat", "strings.repeat"},
    {"string", "pad_left", "strings.pad_left"},
    {"string", "pad_right", "strings.pad_right"},
    {"string", "center", "strings.center"},
    {"string", "capitalize", "strings.capitalize"},
    {"string", "truncate", "strings.truncate"},
    {"string", "is_upper", "strings.is_upper"},
    {"string", "is_lower", "strings.is_lower"},
    {"string", "map", "lists.map"},
    {"string", "filter", "lists.filter"},
    {"string", "reduce", "lists.reduce"},
    {"string", "sum", "lists.sum"},
    {"string", "index_of", "lists.index_of"},
    {"string", "unique", "lists.unique"},
    {"string", "any", "lists.any"},
    {"string", "all", "lists.all"},
    {"string", "flatten", "lists.flatten"},
    {"string", "zip", "lists.zip"},
    {"string", "chunk", "lists.chunk"},
    {"string", "find_index", "lists.find_index"},
    {"string", "take", "lists.take"},
    {"string", "drop", "lists.drop"},
    {"string", "partition", "lists.partition"},
    {"string", "product", "lists.product"},
    {"string", "group_by", "lists.group_by"},
    {"string", "count_by", "lists.count_by"},
    {"string", "min", "lists.min"},
    {"string", "max", "lists.max"},
    {"string", "min_by", "lists.min_by"},
    {"string", "max_by", "lists.max_by"},
    {"string", "last", "lists.last"},
    {"string", "windows", "lists.windows"},
    {"string", "mean", "lists.mean"},
    {"string", "rotate", "lists.rotate"},
    {"string", "sum_by", "lists.sum_by"},
    {"string", "copy", "lists.copy"},
    {"string", "sort_by", "lists.sort_by"},
    {"string", "sort", "lists.sort"},
    {"string", "title", "strings.title"},
    {"string", "zfill", "strings.zfill"},
    {"string", "is_blank", "strings.is_blank"},
    {"string", "swapcase", "strings.swapcase"},
    {"string", "is_alnum", "strings.is_alnum"},
    {"string", "trim_chars", "strings.trim_chars"},
    {"string", "indent", "strings.indent"},
    {"string", "dedent", "strings.dedent"},
    {"string", "wrap", "strings.wrap"},
    {"string", "rot13", "strings.rot13"},
    {"string", "is_ascii", "strings.is_ascii"},
    {"string", "quote", "strings.quote"},
    {"string", "rpartition", "strings.rpartition"},
    {"string", "expand_tabs", "strings.expand_tabs"},
    {"string", "squeeze", "strings.squeeze"},
    {"string", "slug", "strings.slug"},
    {"string", "ensure_prefix", "strings.ensure_prefix"},
    {"string", "ensure_suffix", "strings.ensure_suffix"},
    {"string", "camel_case", "strings.camel_case"},
    {"string", "snake_case", "strings.snake_case"},
    {"string", "kebab_case", "strings.kebab_case"},
    {"string", "find_all", "strings.find_all"},
    {"string", "replace_last", "strings.replace_last"},
    {"string", "between", "strings.between"},
    {"string", "initials", "strings.initials"},
    {"string", "reverse_words", "strings.reverse_words"},
    {"string", "mask", "strings.mask"},
    {"string", "edit_distance", "strings.edit_distance"},
    {"string", "hamming", "strings.hamming"},
    {"string", "char_counts", "strings.char_counts"},
    {"string", "starts_with_any", "strings.starts_with_any"},
    {"string", "ends_with_any", "strings.ends_with_any"},
    {"string", "insert_at", "strings.insert_at"},
    {"string", "is_int", "strings.is_int"},
    {"string", "is_hex", "strings.is_hex"},
    {"string", "splitn", "strings.splitn"},
};
static const char *method_spell(const char *type, const char *name) {
    size_t i, n = sizeof kMethods / sizeof kMethods[0];
    for (i = 0; i < n; ++i)
        if (strcmp(kMethods[i].type, type) == 0 && strcmp(kMethods[i].name, name) == 0)
            return kMethods[i].spell;
    return NULL;
}

/* Copy up to *left characters of s into out. Returns 1 when s did not fit. */
static int take_chars(const char *s, size_t len, size_t *left, char *out, size_t *n, size_t cap) {
    size_t pos = 0;
    while (pos < len) {
        size_t k = rl_utf8_char_size(s, len, pos);
        if (*left == 0 || *n + k >= cap) return 1;
        memcpy(out + *n, s + pos, k);
        *n += k;
        pos += k;
        *left -= 1;
    }
    return 0;
}

/* spell(inside), at most 80 characters. A longer call keeps the first 80 and adds "...".
 * The same cut is in src/interp/interp.cpp and selfhost/interp.relic. */
static void cap_call(const char *spell, const char *inside, char *out, size_t cap) {
    size_t left = 80, n = 0;
    int more = 0;
    if (!inside) inside = "";
    more |= take_chars(spell, strlen(spell), &left, out, &n, cap);
    more |= take_chars("(", 1, &left, out, &n, cap);
    more |= take_chars(inside, strlen(inside), &left, out, &n, cap);
    more |= take_chars(")", 1, &left, out, &n, cap);
    if (more && n + 3 < cap) {
        memcpy(out + n, "...", 3);
        n += 3;
    }
    out[n] = '\0';
}

static int module_missing(rl_ctx *cx, rl_module *m, const char *name) {
    size_t len, best_d, i;
    const char *best;
    if (!m->ready) return rl_fail(cx, "module '%s' has no '%s' (yet)", m->name->data, name);
    len = strlen(name);
    best_d = (size_t)-1;
    best = NULL;
    if (m->scope) {
        for (i = 0; i < m->nnames && i < m->scope->n; ++i) {
            const char *c = m->snames[i];
            if (!c || c[0] == '_' || m->scope->slots[i].k == RL_UNSET) continue;
            best = suggest(name, len, best, &best_d, c);
        }
    } else if (m->names) {
        for (i = 0; i < m->names->used; ++i) {
            const rl_str *c = m->names->keys[i];
            if (!c || c->len == 0 || c->data[0] == '_') continue;
            best = suggest(name, len, best, &best_d, c->data);
        }
    }
    if (best) return rl_fail(cx, "module '%s' has no '%s' (did you mean '%s'?)", m->name->data, name, best);
    return rl_fail(cx, "module '%s' has no '%s'", m->name->data, name);
}

int rl_method(rl_ctx *cx, rl_value obj, const char *name, const char *inside, rl_value *out) {
    const char *type = NULL;
    const char *spell;
    int missing_map = 0;
    *out = rl_none();
    if (!inside) inside = "";
    if (obj.k == RL_LIST) type = "list";
    else if (obj.k == RL_STR) type = "string";
    else if (obj.k == RL_MAP) {
        if (rl_map_get(M(obj), name, strlen(name))) return rl_field(cx, obj, name, out);
        type = "map";
        missing_map = 1;
    }
    spell = type ? method_spell(type, name) : NULL;
    if (spell) {
        char shown[384];
        cap_call(spell, inside, shown, sizeof shown);
        if (missing_map)
            return rl_fail(cx, "map has no key '%s' (write %s)", name, shown);
        return rl_fail(cx, "cannot read a field of %s (write %s)", rl_a_type(obj), shown);
    }
    return rl_field(cx, obj, name, out);
}

int rl_field(rl_ctx *cx, rl_value obj, const char *name, rl_value *out) {
    size_t len = strlen(name);
    rl_value *v;
    *out = rl_none();
    if (obj.k == RL_MODULE) {
        rl_module *m = (rl_module *)obj.u.o;
        if (name[0] == '_') return rl_fail(cx, "'%s' is private to module '%s'", name, m->name->data);
        v = NULL;
        if (m->scope) {
            size_t i;
            for (i = 0; i < m->nnames && i < m->scope->n; ++i)
                if (strcmp(m->snames[i], name) == 0 && m->scope->slots[i].k != RL_UNSET) v = &m->scope->slots[i];
        } else if (m->names) {
            v = rl_map_get(m->names, name, len);
        }
        if (!v) return module_missing(cx, m, name);
        *out = rl_retain(*v);
        return RL_OK;
    }
    if (obj.k != RL_MAP) return rl_fail(cx, "cannot read a field of %s", rl_a_type(obj));
    v = rl_map_get(M(obj), name, len);
    if (!v) return no_key(cx, M(obj), name, len);
    *out = rl_retain(*v);
    return RL_OK;
}

int rl_set_field(rl_ctx *cx, rl_value obj, const char *name, rl_value v) {
    rl_value k;
    if (obj.k == RL_MODULE)
        return rl_fail(cx, "cannot change a module's names from outside; give it a function that does it");
    if (obj.k != RL_MAP) return rl_fail(cx, "cannot set a field on %s", rl_a_type(obj));
    k = rl_str_c(name);
    rl_map_set(M(obj), S(k), v);
    rl_release(k);
    return RL_OK;
}

int rl_range_start(rl_ctx *cx, rl_value av) {
    long long a;
    return whole(cx, av, "range start", &a);
}

int rl_range(rl_ctx *cx, rl_value av, rl_value bv, rl_value *out) {
    long long a = 0, b = 0, i;
    rl_value l;
    *out = rl_none();
    if (whole(cx, av, "range start", &a)) { cx->err_arg = 1; return RL_ERR; }
    if (whole(cx, bv, "range end", &b)) { cx->err_arg = 2; return RL_ERR; }
    /* Subtract unsigned endpoints only for ascending ranges. The distance
     * can span the entire signed range without overflowing. */
    if (b > a && (unsigned long long)b - (unsigned long long)a > 10000000ULL)
        return rl_fail(cx, "range is too large");
    l = rl_list_new(b > a ? (size_t)(b - a) : 0);
    for (i = a; i < b; ++i) rl_list_push(L(l), rl_int(i));
    *out = l;
    return RL_OK;
}

int rl_cond(rl_ctx *cx, rl_value v, const char *what, int *truth) {
    if (v.k != RL_BOOL) return rl_fail(cx, "%s must be true or false, got %s", what, rl_type_name(v));
    *truth = v.u.b;
    return RL_OK;
}

int rl_loop_items(rl_ctx *cx, rl_value src, rl_value *out) {
    size_t i;
    rl_value l;
    *out = rl_none();
    if (src.k == RL_LIST) {
        l = rl_list_new(L(src)->n);
        for (i = 0; i < L(src)->n; ++i) rl_list_push(L(l), L(src)->items[i]);
    } else if (src.k == RL_STR) {
        rl_str *s = S(src);
        l = rl_list_new(0);
        for (i = 0; i < s->len;) {
            size_t n = rl_utf8_char_size(s->data, s->len, i);
            rl_value c = rl_str_new(s->data + i, n);
            rl_list_push(L(l), c);
            rl_release(c);
            i += n;
        }
    } else if (src.k == RL_MAP) {
        l = rl_list_new(M(src)->count);
        for (i = 0; i < M(src)->used; ++i)
            if (M(src)->keys[i]) rl_list_push(L(l), rl_obj_value(&M(src)->keys[i]->h));
    } else {
        return rl_fail(cx, "cannot loop over %s", rl_a_type(src));
    }
    *out = l;
    return RL_OK;
}

int rl_check_type(rl_ctx *cx, const char *type, rl_value v, const char *what) {
    int ok = strcmp(type, "any") == 0 || (strcmp(type, "number") == 0 ? is_num(v) : strcmp(type, rl_type_name(v)) == 0);
    if (!ok) return rl_fail(cx, "%s %s, got %s", what, type, rl_type_name(v));
    return RL_OK;
}

/* num("...") follows the host's parse_num: an optional sign, then digits (an
 * int when it fits, else a float), "nan", "inf" or "infinity" in any case, hex
 * "0x1F" (an int when it fits), or a decimal float. A float too small rounds
 * like a literal (1e-400 is 0.0); one too large is not a number. */
static int same_word(const char *s, size_t n, const char *w) {
    size_t k, wn = strlen(w);
    if (n != wn) return 0;
    for (k = 0; k < n; ++k) {
        char c = s[k];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if (c != w[k]) return 0;
    }
    return 1;
}

static int parse_num_text(rl_ctx *cx, const char *s, size_t len, rl_value *out) {
    size_t i, j;
    int neg;
    char *end;
    double d;
    *out = rl_none();
    if (len == 0 || s[0] == ' ' || (s[0] >= '\t' && s[0] <= '\r') || strlen(s) != len) goto bad;
    neg = s[0] == '-';
    i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
    if (i == len) goto bad;
    if (same_word(s + i, len - i, "nan")) { *out = rl_float(NAN); return RL_OK; }
    if (same_word(s + i, len - i, "inf") || same_word(s + i, len - i, "infinity")) {
        *out = rl_float(neg ? -HUGE_VAL : HUGE_VAL);
        return RL_OK;
    }
    if (len - i > 2 && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
        unsigned long long m = 0;
        int fits = 1, all = 1;
        for (j = i + 2; j < len; ++j) {
            int c = s[j], dg;
            if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
            dg = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
            if (dg < 0) { all = 0; break; }
            if (m > (~0ULL >> 4)) fits = 0;
            else m = m * 16 + (unsigned)dg;
        }
        if (all && fits && m <= (neg ? 9223372036854775808ULL : 9223372036854775807ULL)) {
            *out = rl_int(neg ? (m == 9223372036854775808ULL ? LLONG_MIN : -(long long)m) : (long long)m);
            return RL_OK;
        }
    } else {
        int digits = 1;
        if (!(s[i] >= '0' && s[i] <= '9') && s[i] != '.') goto bad;
        for (j = i; j < len; ++j)
            if (s[j] < '0' || s[j] > '9') digits = 0;
        if (digits) {
            long long v;
            errno = 0;
            v = strtoll(s, NULL, 10);
            if (errno != ERANGE) { *out = rl_int(v); return RL_OK; }
        }
    }
    /* a decimal float, a hex float (0x1.8p3) or a hex int past the int range */
    errno = 0;
    d = strtod(s, &end);
    if ((size_t)(end - s) != len || isinf(d)) goto bad;
    *out = rl_float(d);
    return RL_OK;
bad:
    return rl_fail_wrap(cx, "not a number: \"", s, len, "\"");
}

int rl_parse_num(rl_ctx *cx, const char *s, size_t len, rl_value *out) {
    char small[128];
    char *text = small;
    int status;
    /* The public API accepts a byte span. C number readers need a trailing
     * NUL, including when the span is only a prefix of a larger buffer. */
    if (len >= sizeof small) {
        if (len == (size_t)-1) abort();
        text = (char *)malloc(len + 1);
        if (!text) abort();
    }
    if (len) memcpy(text, s, len);
    text[len] = 0;
    status = parse_num_text(cx, text, len, out);
    if (text != small) free(text);
    return status;
}
