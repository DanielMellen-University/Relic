/* test_runtime.c: unit tests for the C runtime. Expected strings come from
 * the C++ host (relic 1.0.2) so the two stay in step. Ends by checking that
 * every container and string was freed. */
#include "../relic.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "gfx_scale.h"   /* src/builtins: the high-DPI math of both graphics modules */

static int g_pass = 0, g_fail = 0;
static rl_ctx cx;

#define L(v) ((rl_list *)(v).u.o)
#define M(v) ((rl_map *)(v).u.o)
#define SD(v) (((rl_str *)(v).u.o)->data)

static void check(int ok, const char *what, int line) {
    if (ok) ++g_pass;
    else { ++g_fail; fprintf(stderr, "FAIL line %d: %s\n", line, what); }
}
#define CHECK(c) check((c) != 0, #c, __LINE__)

/* Shows v (and releases it), compares with want. */
static void show_is(rl_value v, const char *want, int line) {
    rl_value s = rl_show(v);
    int ok = strcmp(SD(s), want) == 0;
    if (!ok) fprintf(stderr, "  got  [%s]\n  want [%s]\n", SD(s), want);
    check(ok, want, line);
    rl_release(s);
    rl_release(v);
}
#define SHOW(v, want) show_is((v), (want), __LINE__)

/* r must be RL_ERR with message want; clears the error. */
static void err_is(int r, const char *want, int line) {
    rl_value e, msg;
    int ok = r == RL_ERR && cx.has_err && strcmp(cx.err_msg->data, want) == 0;
    if (!ok) fprintf(stderr, "  got  [%s]\n  want [%s]\n", cx.has_err ? cx.err_msg->data : "(no error)", want);
    check(ok, want, line);
    if (rl_catch(&cx, &e)) {
        rl_field(&cx, e, "message", &msg);
        rl_release(msg);
        rl_release(e);
    }
}
#define ERR(r, want) err_is((r), (want), __LINE__)

static rl_value S(const char *s) { return rl_str_c(s); }

/* T(): a string the test borrows; all are released by drop_temps(). */
static rl_value g_temps[64];
static int g_ntemps = 0;
static rl_value T(const char *s) { return g_temps[g_ntemps++] = rl_str_c(s); }
static void drop_temps(void) { while (g_ntemps) rl_release(g_temps[--g_ntemps]); }

/* Calls a built-in by name with n borrowed args; *out owned. */
static int call(const char *name, int n, const rl_value *args, rl_value *out) {
    rl_value f;
    int r;
    if (!rl_builtin(name, &f)) { fprintf(stderr, "no built-in %s\n", name); exit(2); }
    r = rl_call(&cx, f, n, args, out);
    rl_release(f);
    return r;
}
static rl_value call1(const char *name, rl_value a) {
    rl_value out;
    if (call(name, 1, &a, &out)) { fprintf(stderr, "unexpected error in %s: %s\n", name, cx.err_msg->data); exit(2); }
    return out;
}
static rl_value calls(const char *name, const char *arg) {
    rl_value a = S(arg), r = call1(name, a);
    rl_release(a);
    return r;
}
static rl_value op(int (*f)(rl_ctx *, rl_value, rl_value, rl_value *), rl_value a, rl_value b) {
    rl_value out;
    if (f(&cx, a, b, &out)) { fprintf(stderr, "unexpected error: %s\n", cx.err_msg->data); exit(2); }
    rl_release(a);
    rl_release(b);
    return out;
}

static void set(rl_value map, const char *k, rl_value v) {
    rl_value key = S(k);
    rl_map_set(M(map), (rl_str *)key.u.o, v);
    rl_release(key);
    rl_release(v);
}
static void push(rl_value list, rl_value v) { rl_list_push(L(list), v); rl_release(v); }

static void test_numbers(void) {
    SHOW(op(rl_add, rl_int(1), rl_int(2)), "3");
    SHOW(op(rl_div, rl_int(7), rl_int(2)), "3.5");
    SHOW(op(rl_mod, rl_int(7), rl_int(-3)), "-2");
    SHOW(op(rl_mod, rl_int(-7), rl_int(3)), "2");
    SHOW(op(rl_mul, rl_float(2.0), rl_int(3)), "6.0");
    SHOW(op(rl_add, rl_float(0.1), rl_float(0.2)), "0.3");
    SHOW(rl_float(1e20), "1e+20");
    SHOW(op(rl_mul, rl_float(1e300), rl_float(1e10)), "inf");
    SHOW(rl_float(3.0), "3.0");
    SHOW(op(rl_div, rl_int(1), rl_int(3)), "0.333333333333333");
    SHOW(rl_float(-0.0), "-0.0");
    SHOW(rl_float(1e17), "1e+17");
    SHOW(rl_float(1.5e-7), "1.5e-07");
    {
        rl_value r;
        ERR(rl_add(&cx, rl_int(9223372036854775807LL), rl_int(1), &r), "int overflow");
        ERR(rl_mul(&cx, rl_int(4611686018427387904LL), rl_int(2), &r), "int overflow");
        ERR(rl_neg(&cx, rl_int(-9223372036854775807LL - 1), &r), "int overflow");
        ERR(rl_div(&cx, rl_int(1), rl_int(0), &r), "division by zero");
        ERR(rl_mod(&cx, rl_float(1), rl_float(0), &r), "division by zero");
        SHOW(op(rl_mod, rl_int(-9223372036854775807LL - 1), rl_int(-1)), "0");
        CHECK(rl_mul(&cx, rl_int(-3037000499LL), rl_int(3037000499LL), &r) == RL_OK && r.u.i == -9223372030926249001LL);
    }
}

static void test_strings(void) {
    rl_value h = S("h\xc3\xa9llo"), r, a[3];
    SHOW(call1("len", h), "5");
    CHECK(rl_index(&cx, h, rl_int(1), &r) == RL_OK);
    SHOW(r, "\xc3\xa9");
    a[0] = h; a[1] = rl_int(1); a[2] = rl_int(3);
    CHECK(call("slice", 3, a, &r) == RL_OK);
    SHOW(r, "\xc3\xa9l");
    /* a whole float past the int range is the nearest int: the end of a slice is clamped */
    a[0] = T("abc"); a[1] = rl_int(0); a[2] = rl_float(1e300);
    CHECK(call("slice", 3, a, &r) == RL_OK);
    SHOW(r, "abc");
    a[1] = rl_float(-1e300); a[2] = rl_int(2);
    CHECK(call("slice", 3, a, &r) == RL_OK);
    SHOW(r, "ab");
    SHOW(calls("ord", "\xc3\xa9"), "233");
    SHOW(call1("chr", rl_int(233)), "\xc3\xa9");
    SHOW(call1("chr", rl_int(128512)), "\xf0\x9f\x98\x80");
    SHOW(call1("str", rl_int(12)), "12");
    ERR(rl_index(&cx, T("abc"), rl_int(5), &r), "string index 5 is out of range (size 3)");
    rl_release(h);
    h = S("\xff" "a");   /* a bad byte counts as one character */
    SHOW(call1("len", h), "2");
    rl_release(h);
    {
        rl_value x = S("ab"), y = S("cd"), z;
        SHOW(op(rl_add, rl_retain(x), rl_retain(y)), "abcd");
        CHECK(rl_compare(&cx, ">", y, x, &z) == RL_OK && z.u.b == 1);
        CHECK(rl_in(&cx, T("ell"), T("hello"), &z) == RL_OK && z.u.b == 1);
        ERR(rl_in(&cx, rl_int(1), T("x"), &z), "can only look for a string inside a string");
        rl_release(x);
        rl_release(y);
    }
}

/* rl_str_offset against a plain walk, on a long string of mixed widths
 * with bad bytes in it (long enough for the table of marks). */
static void test_string_offsets(void) {
    static const char *pieces[] = {"a", "\xc3\xa9", "\xe2\x82\xac", "\xf0\x9f\x98\x80", "\xff", "\xc3"};
    char buf[4096];
    size_t len = 0, i, chars = 0, at = 0, bad = 0;
    rl_value v, r, a[3];
    rl_str *s;
    for (i = 0; len < 2000; ++i) {
        const char *p = pieces[(i * 7 + i / 3) % 6];
        size_t n = strlen(p);
        memcpy(buf + len, p, n);
        len += n;
    }
    buf[len] = 0;
    v = rl_str_new(buf, len);
    s = (rl_str *)v.u.o;
    for (i = 0; i <= rl_str_chars(s) + 2; ++i) {  /* in order */
        size_t want = at;
        if (rl_str_offset(s, i) != want) ++bad;
        if (at < len) { at += rl_utf8_char_size(buf, len, at); ++chars; }
    }
    CHECK(bad == 0);
    CHECK(chars == rl_str_chars(s));
    CHECK(s->marks != NULL);
    for (i = rl_str_chars(s) + 1; i-- > 0;) {  /* backwards, against a fresh walk */
        size_t k, w = 0;
        for (k = 0; k < i && w < len; ++k) w += rl_utf8_char_size(buf, len, w);
        if (rl_str_offset(s, i) != w) ++bad;
    }
    CHECK(bad == 0);
    CHECK(rl_index(&cx, v, rl_int(1), &r) == RL_OK);  /* a, then e acute, euro, 0xff */
    SHOW(r, "\xc3\xa9");
    a[0] = v; a[1] = rl_int(1); a[2] = rl_int(3);
    CHECK(call("slice", 3, a, &r) == RL_OK);
    SHOW(r, "\xc3\xa9\xe2\x82\xac");
    rl_release(v);
}

static void test_num_parse(void) {
    rl_value r;
    SHOW(calls("num", "42"), "42");
    SHOW(calls("num", "-1.5"), "-1.5");
    SHOW(calls("num", "0x1p4"), "16.0");
    SHOW(calls("num", "inf"), "inf");
    SHOW(calls("num", "9223372036854775808"), "9.22337203685478e+18");
    SHOW(call1("int", rl_float(-3.7)), "-3");
    SHOW(calls("int", "12"), "12");
    SHOW(call1("float", rl_int(3)), "3.0");
    {
        rl_value a = S("12x");
        ERR(call("num", 1, &a, &r), "num(): not a number: \"12x\"");
        rl_release(a);
        a = S(" 1");
        ERR(call("num", 1, &a, &r), "num(): not a number: \" 1\"");
        rl_release(a);
        a = S("1e400");
        ERR(call("num", 1, &a, &r), "num(): not a number: \"1e400\"");
        rl_release(a);
        a = rl_float(1e300);
        ERR(call("int", 1, &a, &r), "int(): number is out of the int range");
        /* digits past the range on either side (the negative side read as -2^63 before 1.0.52) */
        a = S("-9223372036854775809");
        ERR(call("int", 1, &a, &r), "int(): number is out of the int range");
        rl_release(a);
        a = S("-0x8000000000000001");
        ERR(call("int", 1, &a, &r), "int(): number is out of the int range");
        rl_release(a);
    }
    SHOW(calls("int", "-9223372036854775808"), "-9223372036854775808");
    SHOW(calls("int", "-0x8000000000000000"), "-9223372036854775808");
    SHOW(calls("int", "-9.2233720368547758e18"), "-9223372036854775808");
}

static void test_containers(void) {
    rl_value l = rl_list_new(0), inner = rl_list_new(0), m = rl_map_new(), r, a[3];
    push(l, rl_int(1));
    push(l, S("a"));
    push(inner, rl_float(2.5));
    push(inner, rl_none());
    push(l, rl_retain(inner));
    set(m, "x", rl_int(1));
    set(m, "a b", S("q\"\n"));
    push(l, rl_retain(m));
    push(l, rl_bool(1));
    SHOW(rl_retain(l), "[1, \"a\", [2.5, none], {x: 1, \"a b\": \"q\\\"\\n\"}, true]");
    rl_release(inner);
    rl_release(m);
    rl_release(l);

    /* order is kept after removes; keys come back in order */
    m = rl_map_new();
    set(m, "b", rl_int(1));
    set(m, "a", rl_int(2));
    set(m, "c", rl_int(3));
    a[0] = m; a[1] = S("a");
    CHECK(call("remove", 2, a, &r) == RL_OK && r.k == RL_INT && r.u.i == 2);
    rl_release(a[1]);
    SHOW(rl_retain(m), "{b: 1, c: 3}");
    SHOW(call1("keys", m), "[\"b\", \"c\"]");
    a[1] = S("zz");
    ERR(call("remove", 2, a, &r), "remove(): map has no key 'zz'");
    rl_release(a[1]);
    ERR(rl_field(&cx, m, "cc", &r), "map has no key 'cc' (did you mean 'c'?)");
    rl_release(m);

    m = rl_map_new();
    set(m, "alpha", rl_int(1));
    ERR(rl_field(&cx, m, "alpah", &r), "map has no key 'alpah' (did you mean 'alpha'?)");
    {
        int i;
        char k[16];
        for (i = 0; i < 1000; ++i) { sprintf(k, "k%d", i); set(m, k, rl_int(i)); }
        CHECK(M(m)->count == 1001);
        CHECK(rl_map_get(M(m), "k777", 4)->u.i == 777);
        for (i = 0; i < 1000; i += 2) {
            rl_value key, old;
            sprintf(k, "k%d", i);
            key = S(k);
            CHECK(rl_map_remove(M(m), k, strlen(k), &old));
            rl_release(old);
            rl_release(key);
        }
        CHECK(M(m)->count == 501 && rl_map_get(M(m), "k999", 4) && !rl_map_get(M(m), "k998", 4));
        /* removes leave holes, squeezed out once they are over half */
        CHECK(M(m)->used - M(m)->holes == 501 && M(m)->holes * 2 <= M(m)->used);
        set(m, "k998", rl_int(-1));  /* a removed key comes back at the end */
        SHOW(call1("len", m), "502");
        r = call1("keys", m);
        CHECK(L(r)->n == 502 && strcmp(SD(L(r)->items[0]), "alpha") == 0
              && strcmp(SD(L(r)->items[1]), "k1") == 0
              && strcmp(SD(L(r)->items[501]), "k998") == 0);
        rl_release(r);
    }
    rl_release(m);

    /* holes in printing, equality and len */
    m = rl_map_new();
    set(m, "a", rl_int(1)); set(m, "b", rl_int(2)); set(m, "c", rl_int(3));
    {
        rl_value old, m2 = rl_map_new();
        CHECK(rl_map_remove(M(m), "a", 1, &old));
        rl_release(old);
        SHOW(rl_retain(m), "{b: 2, c: 3}");
        SHOW(call1("len", m), "2");
        set(m2, "c", rl_int(3)); set(m2, "b", rl_int(2));
        CHECK(rl_equal(m, m2));
        rl_release(m2);
    }
    rl_release(m);

    /* removing at the front moves the list's start, not its items; pushing
       reuses those slots once they are half of the allocation */
    l = rl_list_new(0);
    {
        int i;
        for (i = 0; i < 100; ++i) push(l, rl_int(i));
        for (i = 0; i < 70; ++i) {
            rl_value v = rl_list_take(L(l), 0);
            CHECK(v.u.i == i);
        }
        CHECK(L(l)->n == 30 && L(l)->off == 70 && L(l)->items[0].u.i == 70);
        rl_list_insert(L(l), 0, rl_int(-1));  /* into a free slot in front */
        CHECK(L(l)->off == 69 && L(l)->items[0].u.i == -1 && L(l)->items[1].u.i == 70);
        rl_list_insert(L(l), 2, rl_int(-2));
        CHECK(L(l)->items[2].u.i == -2 && L(l)->items[3].u.i == 71 && L(l)->n == 32);
        CHECK(rl_list_take(L(l), 30).u.i == 98 && L(l)->items[30].u.i == 99);
        for (i = 0; i < 200; ++i) push(l, rl_int(1000 + i));
        CHECK(L(l)->n == 231 && L(l)->items[0].u.i == -1 && L(l)->items[30].u.i == 99 && L(l)->items[230].u.i == 1199);
        CHECK(L(l)->off == 0);  /* the room in front was used again */
    }
    rl_release(l);

    l = rl_list_new(0);
    push(l, rl_int(1)); push(l, rl_int(2)); push(l, rl_int(3));
    SHOW(call1("pop", l), "3");
    a[0] = l; a[1] = rl_int(0); a[2] = rl_int(9);
    CHECK(call("insert", 3, a, &r) == RL_OK);
    SHOW(rl_retain(l), "[9, 1, 2]");
    a[1] = rl_int(1);
    SHOW((call("remove", 2, a, &r), r), "1");
    SHOW(rl_retain(l), "[9, 2]");
    ERR(rl_index(&cx, l, rl_int(3), &r), "list index 3 is out of range (size 2)");
    ERR(rl_index(&cx, l, rl_float(0.5), &r), "list index must be a whole number");
    a[1] = rl_int(5);
    ERR(call("insert", 3, a, &r), "insert(): index 5 is out of range");
    a[1] = rl_float(1e30);
    ERR(call("insert", 3, a, &r), "insert(): index 9223372036854775807 is out of range");
    a[1] = rl_float(-1e30);
    ERR(call("remove", 2, a, &r), "remove(): index -9223372036854775808 is out of range");
    CHECK(rl_set_index(&cx, l, rl_int(0), T("x")) == RL_OK);
    SHOW(rl_retain(l), "[\"x\", 2]");
    CHECK(rl_set_index(&cx, l, rl_int(0), rl_int(0)) == RL_OK);
    {
        rl_value l2 = rl_list_new(0), eq;
        push(l2, rl_int(0)); push(l2, rl_float(2.0));
        CHECK(rl_equal(l, l2));
        CHECK(rl_in(&cx, rl_float(2.0), l, &eq) == RL_OK && eq.u.b);
        rl_release(l2);
    }
    SHOW(op(rl_add, rl_retain(l), rl_retain(l)), "[0, 2, 0, 2]");
    rl_release(l);

    CHECK(rl_range(&cx, rl_int(2), rl_int(5), &r) == RL_OK);
    SHOW(r, "[2, 3, 4]");
    ERR(rl_range(&cx, rl_int(0), rl_int(20000000), &r), "range is too large");
    CHECK(rl_loop_items(&cx, T("h\xc3\xa9"), &r) == RL_OK);
    SHOW(r, "[\"h\", \"\xc3\xa9\"]");
}

static void test_errors_and_builtins(void) {
    rl_value r, a[1], f;
    ERR(rl_add(&cx, rl_int(1), T("a"), &r), "cannot add an int and a string");
    ERR(rl_sub(&cx, T("a"), rl_none(), &r), "cannot subtract a string and a none");
    ERR(rl_neg(&cx, T("a"), &r), "cannot negate a string");
    ERR(rl_not(&cx, rl_int(1), &r), "'not' needs true or false, got int");
    a[0] = rl_int(5);
    ERR(call("len", 1, a, &r), "len(): cannot get the length of an int");
    a[0] = S("boom");
    ERR(call("fail", 1, a, &r), "boom");
    rl_release(a[0]);
    a[0] = rl_int(55296);
    ERR(call("chr", 1, a, &r), "chr(): code must be 0 to 1114111 and not 55296 to 57343 (surrogates)");
    a[0] = S("x");
    ERR(call("host_floor", 1, a, &r), "host_floor(): argument must be a number, got string");
    rl_release(a[0]);
    a[0] = rl_int(42);   /* the prompt of host_read_line must be a string (nothing is read) */
    ERR(call("host_read_line", 1, a, &r), "host_read_line(): prompt must be a string, got int");
    a[0] = S("/nonexistent/x");
    ERR(call("host_read_file", 1, a, &r), "host_read_file(): cannot open /nonexistent/x");
    rl_release(a[0]);
    a[0] = S(".");   /* a folder opens on Linux and reads as nothing; it must not read */
    ERR(call("host_read_file", 1, a, &r), "host_read_file(): cannot open .");
    rl_release(a[0]);
    ERR(call("len", 0, a, &r), "len() takes 1 argument, got 0");
    ERR(rl_call(&cx, rl_int(3), 0, NULL, &r), "cannot call an int");
    ERR(rl_cond(&cx, rl_int(1), "'if' condition", (int *)&a[0].u.b), "'if' condition must be true or false, got int");
    ERR(rl_check_type(&cx, "int", T("x"), "parameter 'n' must be"), "parameter 'n' must be int, got string");
    CHECK(rl_check_type(&cx, "number", rl_float(1), "x") == RL_OK);

    /* a positioned error and rl_catch's map */
    rl_fail(&cx, "boom");
    rl_at(&cx, "t.relic", 3, 9);
    rl_at(&cx, "t.relic", 1, 1);   /* the first position wins */
    CHECK(rl_catch(&cx, &r));
    SHOW(r, "{message: \"boom\", line: 3, col: 9}");
    CHECK(!cx.has_err);

    /* the report matches the host's: header, source line, caret */
    {
        FILE *tf = tmpfile();
        char got[256];
        size_t n;
        rl_fail(&cx, "cannot add an int and a string");
        rl_at(&cx, "e.relic", 2, 13);
        rl_report(&cx, tf, "let x = 1\n\tprint(\"\xc3\xa9\", x + \"a\")\r\n");
        rewind(tf);
        n = fread(got, 1, sizeof got - 1, tf);
        got[n] = 0;
        fclose(tf);
        CHECK(strcmp(got, "e.relic:2:13: error: cannot add an int and a string\n"
                          "    \tprint(\"\xc3\xa9\", x + \"a\")\n    \t           ^\n") == 0);
        CHECK(rl_catch(&cx, &r));
        rl_release(r);
    }

    /* a NUL byte in the source line does not cut the line short (read from the file, as a compiled program does) */
    {
        static const char text[] = "let a = 1\nprint(\"a\0b\", x + \"c\")\n";
        static const char want[] = "rl_nul_src.relic:2:14: error: boom\n"
                                   "    print(\"a\0b\", x + \"c\")\n"
                                   "    " "             ^\n";
        const char *name = "rl_nul_src.relic";
        FILE *sf = fopen(name, "wb"), *tf;
        char got[256];
        size_t n;
        CHECK(sf != NULL);
        if (sf) {
            fwrite(text, 1, sizeof text - 1, sf);
            fclose(sf);
            tf = tmpfile();
            rl_fail(&cx, "boom");
            rl_at(&cx, name, 2, 14);
            rl_report(&cx, tf, NULL);
            rewind(tf);
            n = fread(got, 1, sizeof got - 1, tf);
            fclose(tf);
            remove(name);
            CHECK(n == sizeof want - 1 && memcmp(got, want, n) == 0);
            CHECK(rl_catch(&cx, &r));
            rl_release(r);
        }
    }

    CHECK(rl_builtin("print", &f));
    CHECK(rl_builtin("print", &r) && r.u.o == f.u.o);   /* one shared object */
    SHOW(rl_retain(f), "<fun print>");
    rl_release(f);
    rl_release(r);
    SHOW(call1("type", rl_none()), "none");
    SHOW(call1("type", rl_float(1.5)), "float");
    CHECK(rl_builtin("host_names", &f));
    CHECK(rl_call(&cx, f, 0, NULL, &r) == RL_OK && L(r)->n == 83);
    rl_release(r);
    rl_release(f);
    {   /* Byte windows retain malformed groups, valid UTF-8 and NUL bytes. */
        static const char bytes[] = "\x80\xc0\x80\xc3\xa9\0";
        rl_value text = rl_str_new(bytes, sizeof bytes - 1);
        SHOW(call1("host_byte_len", text), "6");
        rl_release(text);
    }
    {   /* host_find counts characters, and skips a match that starts inside one */
        rl_value fa[2];
        fa[0] = rl_str_new("a\xc3\xa9" "b\xc3\xa9", 7);
        fa[1] = rl_str_new("\xc3\xa9", 2);
        SHOW((call("host_find", 2, fa, &r), r), "1");
        rl_release(fa[1]);
        fa[1] = rl_str_new("\xa9", 1);
        SHOW((call("host_find", 2, fa, &r), r), "-1");
        rl_release(fa[1]);
        fa[1] = rl_str_new("", 0);
        SHOW((call("host_find", 2, fa, &r), r), "0");
        rl_release(fa[0]);
        rl_release(fa[1]);
    }
    {   /* host_sort: numbers keep 1 before 1.0 as given; a mixed list gives none */
        rl_value sl = rl_list_new(0);
        rl_list_push(L(sl), rl_int(3));
        rl_list_push(L(sl), rl_int(1));
        rl_list_push(L(sl), rl_float(1.0));
        rl_list_push(L(sl), rl_float(-0.5));
        SHOW((call("host_sort", 1, &sl, &r), r), "[-0.5, 1, 1.0, 3]");
        {
            rl_value sa = rl_str_new("a", 1);
            rl_list_push(L(sl), sa);
            rl_release(sa);
        }
        SHOW((call("host_sort", 1, &sl, &r), r), "none");
        rl_release(sl);
    }
    {   /* rl_add_to: in place only when the slot holds the only reference */
        rl_value x = rl_str_new("ab", 2), y = rl_str_new("c", 1), keep, out;
        int i;
        for (i = 0; i < 40; ++i) {
            CHECK(rl_add_to(&cx, &x, y, &out) == RL_OK && out.u.o == x.u.o);
            rl_release(x);
            x = out;
        }
        CHECK(((rl_str *)x.u.o)->len == 42 && rl_str_chars(((rl_str *)x.u.o)) == 42 && ((rl_str *)x.u.o)->data[42] == 0);
        keep = rl_retain(x);
        CHECK(rl_add_to(&cx, &x, y, &out) == RL_OK && out.u.o != x.u.o && ((rl_str *)keep.u.o)->len == 42 && ((rl_str *)out.u.o)->len == 43);
        rl_release(out);
        rl_release(keep);
        CHECK(rl_add_to(&cx, &x, x, &out) == RL_OK && out.u.o != x.u.o && ((rl_str *)out.u.o)->len == 84);   /* x + x copies */
        rl_release(out);
        rl_release(x);
        rl_release(y);
    }
    SHOW((call("host_gfx_available", 0, NULL, &r), r), "false");   /* relic_rt has the stub */
    ERR(call("host_gfx_open", 0, NULL, &r), "host_gfx_open() takes 3 arguments, got 0");
}

static void test_host(void) {
    rl_value r, a[3];
    const char *dir = "rl_test_tmp";
    a[0] = S(dir);
    CHECK(call("host_make_dir", 1, a, &r) == RL_OK);
    SHOW(call1("host_is_dir", a[0]), "true");
    ERR(call("host_file_size", 1, a, &r), "host_file_size(): cannot get the size of rl_test_tmp");
    rl_release(a[0]);
    a[0] = S("rl_test_tmp/b.txt"); a[1] = S("hi"); a[2] = rl_bool(0);
    CHECK(call("host_write_file", 3, a, &r) == RL_OK);
    rl_release(a[1]);
    a[1] = S("!"); a[2] = rl_bool(1);
    CHECK(call("host_write_file", 3, a, &r) == RL_OK);
    rl_release(a[1]);
    SHOW(call1("host_read_file", a[0]), "hi!");
    SHOW(call1("host_file_size", a[0]), "3");
    SHOW(call1("host_file_exists", a[0]), "true");
    a[1] = S("rl_test_tmp/a.txt");
    CHECK(call("host_rename", 2, a, &r) == RL_OK);
    rl_release(a[0]);
    a[0] = S(dir);
    SHOW(call1("host_list_dir", a[0]), "[\"a.txt\"]");
    {
        /* several names come back sorted by bytes */
        rl_value w[3];
        const char *more[2] = {"rl_test_tmp/c.txt", "rl_test_tmp/Z.txt"};
        int k;
        for (k = 0; k < 2; ++k) {
            w[0] = S(more[k]); w[1] = S(""); w[2] = rl_bool(0);
            CHECK(call("host_write_file", 3, w, &r) == RL_OK);
            rl_release(w[1]);
            rl_release(w[0]);
        }
        SHOW(call1("host_list_dir", a[0]), "[\"Z.txt\", \"a.txt\", \"c.txt\"]");
        for (k = 0; k < 2; ++k) {
            w[0] = S(more[k]);
            CHECK(call("host_remove", 1, w, &r) == RL_OK);
            rl_release(w[0]);
        }
    }
    CHECK(call("host_remove", 1, &a[1], &r) == RL_OK);
    CHECK(call("host_remove", 1, &a[0], &r) == RL_OK);
    SHOW(call1("host_file_exists", a[0]), "false");
    ERR(call("host_remove", 1, &a[0], &r), "host_remove(): cannot remove rl_test_tmp");
    ERR(call("host_list_dir", 1, &a[0], &r), "host_list_dir(): cannot list rl_test_tmp");
    rl_release(a[0]);
    rl_release(a[1]);
    a[0] = rl_int(2); a[1] = rl_int(10);
    CHECK(call("host_pow", 2, a, &r) == RL_OK);
    SHOW(r, "1024.0");
    SHOW(call1("host_sqrt", rl_int(16)), "4.0");
    SHOW(call1("host_floor", rl_float(2.7)), "2.0");
    {
        rl_value t0, t1;
        CHECK(call("host_clock", 0, NULL, &t0) == RL_OK);
        a[0] = rl_int(5);
        CHECK(call("host_sleep", 1, a, &r) == RL_OK);
        CHECK(call("host_clock", 0, NULL, &t1) == RL_OK && t1.u.f - t0.u.f >= 0.004);
        CHECK(call("host_now", 0, NULL, &t0) == RL_OK && t0.u.f > 1.7e9);
        CHECK(call("host_cwd", 0, NULL, &r) == RL_OK && r.k == RL_STR && strchr(SD(r), '\\') == NULL);
        rl_release(r);
    }
    SHOW(call("args", 0, NULL, &r) == RL_OK ? r : rl_none(), "[\"one\", \"two\"]");
}

/* ---- cycles, deep nesting, leaks ---- */

static void test_cycles(void) {
    size_t before = rl_live_objects(), freed;
    rl_value l = rl_list_new(0), m = rl_map_new(), keep = rl_list_new(0), r;
    push(l, rl_retain(l));                 /* a list that holds itself */
    SHOW(rl_retain(l), "[[...]]");
    set(m, "me", rl_retain(m));            /* a map that holds itself */
    push(keep, rl_retain(keep));           /* a cycle still held from outside */
    rl_release(l);
    rl_release(m);
    CHECK(rl_live_objects() == before + 3);
    freed = rl_gc_collect();
    CHECK(freed == 2);
    CHECK(rl_live_objects() == before + 1);
    SHOW(rl_retain(keep), "[[...]]");
    rl_release(keep);
    CHECK(rl_gc_collect() == 1);

    /* a closure that holds itself through its scope: fun in a slot of its env */
    {
        rl_scope *s = rl_scope_new(NULL, 1);
        rl_value f = rl_fun_new("bump", NULL, 0, s);
        s->slots[0] = rl_retain(f);
        rl_scope_release(s);
        rl_release(f);
        CHECK(rl_live_objects() == before + 2);
        CHECK(rl_gc_collect() == 2);
    }
    CHECK(rl_live_objects() == before);

    /* the call-site collector runs when there are many containers */
    {
        int i;
        for (i = 0; i < 250000; ++i) {
            rl_value x = rl_list_new(0);
            push(x, rl_retain(x));
            rl_release(x);
            if (i % 1000 == 0) rl_gc_maybe();
        }
        CHECK(rl_live_objects() < before + 200001);
        rl_gc_collect();
        CHECK(rl_live_objects() == before);
    }

    /* a list nested a million deep frees without recursing */
    {
        int i;
        rl_value top = rl_list_new(0);
        for (i = 0; i < 1000000; ++i) {
            rl_value next = rl_list_new(1);
            push(next, top);
            top = next;
        }
        rl_release(top);
        CHECK(rl_live_objects() == before);
    }
    (void)r;
}

/* Calls generated code (cgen) uses on top of the C1 ABI. */
static void test_codegen_support(void) {
    rl_value r, l, parts[3], one = rl_int(1), unset = rl_unset();
    const char *names[2] = {"total", "count"};
    const rl_value *slots[2];
    /* rl_at3 picks the operand the failing call named: index errors point at
       the index, range errors at the bad end, others at the node. */
    l = rl_list_new(0);
    CHECK(rl_index(&cx, l, rl_int(4), &r) == RL_ERR);
    rl_at3(&cx, "t.relic", 0, 1, 5, 1, 1, 1, 7);
    CHECK(rl_catch(&cx, &r));
    SHOW(r, "{message: \"list index 4 is out of range (size 0)\", line: 1, col: 7}");
    rl_release(l);
    CHECK(rl_add(&cx, rl_int(1), T("a"), &r) == RL_ERR);
    rl_at3(&cx, "t.relic", 0, 2, 3, 2, 1, 2, 5);
    CHECK(rl_catch(&cx, &r));
    SHOW(r, "{message: \"cannot add an int and a string\", line: 2, col: 3}");
    /* undefined names suggest a close visible name or built-in; an unset
       slot (a `let` not reached yet) is not offered */
    slots[0] = &one;
    slots[1] = &unset;
    ERR(rl_fail_undefined(&cx, "totl", 2, names, slots), "'totl' is not defined (did you mean 'total'?)");
    ERR(rl_fail_undefined(&cx, "coutn", 2, names, slots), "'coutn' is not defined");
    ERR(rl_fail_undefined(&cx, "prnt", 0, NULL, NULL), "'prnt' is not defined (did you mean 'print'?)");
    ERR(rl_fail_undefined(&cx, "null", 0, NULL, NULL), "'null' is not defined (none is the empty value, not 'null')");
    ERR(rl_fail_undefined(&cx, "None", 0, NULL, NULL), "'None' is not defined (the empty value is written 'none')");
    ERR(rl_fail_undefined(&cx, "undefined", 0, NULL, NULL), "'undefined' is not defined (an unset value is 'none')");
    ERR(rl_fail_undefined(&cx, "True", 0, NULL, NULL), "'True' is not defined (the boolean is written 'true')");
    ERR(rl_fail_undefined(&cx, "False", 0, NULL, NULL), "'False' is not defined (the boolean is written 'false')");
    ERR(rl_fail_undefined(&cx, "length", 0, NULL, NULL), "'length' is not defined (the length of a value is len(value))");
    ERR(rl_fail_undefined(&cx, "echo", 0, NULL, NULL), "'echo' is not defined (printing is print(...))");
    ERR(rl_fail_undefined(&cx, "continue", 0, NULL, NULL), "'continue' is not defined (the loop keyword is 'next', not 'continue')");
    ERR(rl_fail_undefined(&cx, "foreach", 0, NULL, NULL), "'foreach' is not defined (loops are written 'for name in list')");
    ERR(rl_fail_undefined(&cx, "nil", 0, NULL, NULL), "'nil' is not defined (the empty value is 'none', not 'nil')");
    ERR(rl_fail_undefined(&cx, "finally", 0, NULL, NULL), "'finally' is not defined (Relic has no finally; put that code after try and catch)");
    ERR(rl_fail_undefined(&cx, "Infinity", 0, NULL, NULL), "'Infinity' is not defined (an infinite float is float('inf'))");
    ERR(rl_fail_undefined(&cx, "nan", 0, NULL, NULL), "'nan' is not defined (a non-number is float('nan'))");
    ERR(rl_fail_undefined(&cx, "NaN", 0, NULL, NULL), "'NaN' is not defined (a non-number is float('nan'))");
    ERR(rl_fail_undefined(&cx, "PI", 0, NULL, NULL), "'PI' is not defined (pi is math.pi, from std/math)");
    ERR(rl_fail_undefined(&cx, "pi", 0, NULL, NULL), "'pi' is not defined (pi is math.pi, from std/math)");
    ERR(rl_fail_undefined(&cx, "open", 0, NULL, NULL), "'open' is not defined (read or write a file with std/files)");
    ERR(rl_fail_undefined(&cx, "prompt", 0, NULL, NULL), "'prompt' is not defined (read a line with os.prompt, from std/os)");
    ERR(rl_fail_undefined(&cx, "math", 0, NULL, NULL), "'math' is not defined (math functions are in std/math)");
    ERR(rl_fail_undefined(&cx, "json", 0, NULL, NULL), "'json' is not defined (parse and write text with std/json)");
    ERR(rl_fail_undefined(&cx, "sort", 0, NULL, NULL), "'sort' is not defined (sort a list with lists.sort, from std/lists)");
    ERR(rl_fail_undefined(&cx, "reduce", 0, NULL, NULL), "'reduce' is not defined (reduce is lists.reduce, from std/lists)");
    ERR(rl_fail_undefined(&cx, "filter", 0, NULL, NULL), "'filter' is not defined (filter is lists.filter, from std/lists)");
    ERR(rl_fail_undefined(&cx, "pass", 0, NULL, NULL), "'pass' is not defined (Relic has no pass; leave the block empty)");
    ERR(rl_fail_undefined(&cx, "include", 0, NULL, NULL), "'include' is not defined (modules are loaded with 'use', not 'include')");
    ERR(rl_fail_undefined(&cx, "require", 0, NULL, NULL), "'require' is not defined (modules are loaded with 'use', not 'require')");
    ERR(rl_fail_undefined(&cx, "lambda", 0, NULL, NULL), "'lambda' is not defined (a function is written 'fun name() = ...')");
    ERR(rl_fail_undefined(&cx, "throw", 0, NULL, NULL), "'throw' is not defined (raise an error with fail(message))");
    ERR(rl_fail_undefined(&cx, "raise", 0, NULL, NULL), "'raise' is not defined (raise an error with fail(message))");
    ERR(rl_fail_undefined(&cx, "quit", 0, NULL, NULL), "'quit' is not defined (leave with os.exit(code), from std/os)");
    ERR(rl_fail_undefined(&cx, "exit", 0, NULL, NULL), "'exit' is not defined (leave with os.exit(code), from std/os)");
    ERR(rl_fail_undefined(&cx, "push", 0, NULL, NULL), "'push' is not defined (add an item with append(list, item))");
    ERR(rl_fail_undefined(&cx, "cls", 0, NULL, NULL), "'cls' is not defined (Relic has no cls; pass the value as a parameter)");
    ERR(rl_fail_undefined(&cx, "super", 0, NULL, NULL), "'super' is not defined (Relic has no super; pass the outer value as a parameter)");
    ERR(rl_fail_undefined(&cx, "this", 0, NULL, NULL), "'this' is not defined (Relic has no this; pass the value as a parameter)");
    ERR(rl_fail_undefined(&cx, "self", 0, NULL, NULL), "'self' is not defined (Relic has no self; pass the value as a parameter)");
    ERR(rl_fail_undefined(&cx, "sizeof", 0, NULL, NULL), "'sizeof' is not defined (the length of a value is len(value))");
    ERR(rl_fail_undefined(&cx, "size", 0, NULL, NULL), "'size' is not defined (the length of a value is len(value))");
    ERR(rl_fail_undefined(&cx, "console", 0, NULL, NULL), "'console' is not defined (printing is print(...))");
    ERR(rl_fail_undefined(&cx, "cout", 0, NULL, NULL), "'cout' is not defined (printing is print(...))");
    ERR(rl_fail_undefined(&cx, "puts", 0, NULL, NULL), "'puts' is not defined (printing is print(...))");
    ERR(rl_fail_undefined(&cx, "Nil", 0, NULL, NULL), "'Nil' is not defined (the empty value is 'none', not 'Nil')");
    ERR(rl_fail_undefined(&cx, "nullptr", 0, NULL, NULL), "'nullptr' is not defined (the empty value is 'none', not 'nullptr')");
    ERR(rl_fail_undefined(&cx, "Null", 0, NULL, NULL), "'Null' is not defined (the empty value is 'none', not 'Null')");
    ERR(rl_fail_undefined(&cx, "NULL", 0, NULL, NULL), "'NULL' is not defined (the empty value is 'none', not 'NULL')");
    ERR(rl_fail_undefined(&cx, "sqrt", 0, NULL, NULL), "'sqrt' is not defined (sqrt is math.sqrt, from std/math)");
    ERR(rl_fail_undefined(&cx, "abs", 0, NULL, NULL), "'abs' is not defined (abs is math.abs, from std/math)");
    ERR(rl_fail_undefined(&cx, "round", 0, NULL, NULL), "'round' is not defined (round is math.round, from std/math)");
    ERR(rl_fail_undefined(&cx, "upper", 0, NULL, NULL), "'upper' is not defined (upper is strings.upper, from std/strings)");
    ERR(rl_fail_undefined(&cx, "lower", 0, NULL, NULL), "'lower' is not defined (lower is strings.lower, from std/strings)");
    ERR(rl_fail_undefined(&cx, "split", 0, NULL, NULL), "'split' is not defined (split is strings.split, from std/strings)");
    ERR(rl_fail_undefined(&cx, "join", 0, NULL, NULL), "'join' is not defined (join is strings.join, from std/strings)");
    ERR(rl_fail_undefined(&cx, "map", 0, NULL, NULL), "'map' is not defined (map is lists.map, from std/lists)");
    ERR(rl_fail_undefined(&cx, "zip", 0, NULL, NULL), "'zip' is not defined (zip is lists.zip, from std/lists)");
    ERR(rl_fail_undefined(&cx, "range", 0, NULL, NULL), "'range' is not defined (a range is written a..b, as in for i in 0..n)");
    ERR(rl_fail_undefined(&cx, "Math", 0, NULL, NULL), "'Math' is not defined (math functions are in std/math)");
    ERR(rl_fail_undefined(&cx, "JSON", 0, NULL, NULL), "'JSON' is not defined (parse and write text with std/json)");
    ERR(rl_fail_undefined(&cx, "parseInt", 0, NULL, NULL), "'parseInt' is not defined (turn text into a number with num(text))");
    ERR(rl_fail_undefined(&cx, "toString", 0, NULL, NULL), "'toString' is not defined (turn a value into text with str(value))");
    ERR(rl_fail_undefined(&cx, "String", 0, NULL, NULL), "'String' is not defined (turn a value into text with str(value))");
    ERR(rl_fail_undefined(&cx, "isinstance", 0, NULL, NULL), "'isinstance' is not defined (the type of a value is type(value))");
    ERR(rl_fail_undefined(&cx, "min", 0, NULL, NULL), "'min' is not defined (min is math.min for two numbers, or lists.min for a list)");
    ERR(rl_fail_undefined(&cx, "max", 0, NULL, NULL), "'max' is not defined (max is math.max for two numbers, or lists.max for a list)");
    ERR(rl_fail_undefined(&cx, "end", 0, NULL, NULL), "'end' is not defined (blocks end where the indentation does; delete 'end')");
    ERR(rl_fail_undefined(&cx, "sorted", 0, NULL, NULL), "'sorted' is not defined (sorted is lists.sort, from std/lists, which gives a new list)");
    ERR(rl_fail_undefined(&cx, "reversed", 0, NULL, NULL), "'reversed' is not defined (reversed is lists.reverse for a list, or strings.reverse for text)");
    ERR(rl_fail_undefined(&cx, "enumerate", 0, NULL, NULL), "'enumerate' is not defined (enumerate is lists.enumerate, from std/lists)");
    ERR(rl_fail_undefined(&cx, "ceil", 0, NULL, NULL), "'ceil' is not defined (ceil is math.ceil, from std/math)");
    ERR(rl_fail_undefined(&cx, "trim", 0, NULL, NULL), "'trim' is not defined (trim is strings.trim, from std/strings)");
    ERR(rl_fail_undefined(&cx, "replace", 0, NULL, NULL), "'replace' is not defined (replace is strings.replace, from std/strings)");
    ERR(rl_fail_undefined(&cx, "contains", 0, NULL, NULL), "'contains' is not defined (test for an item or a part of text with 'x in value')");
    ERR(rl_fail_undefined(&cx, "includes", 0, NULL, NULL), "'includes' is not defined (test for an item or a part of text with 'x in value')");
    ERR(rl_fail_undefined(&cx, "indexOf", 0, NULL, NULL), "'indexOf' is not defined (indexOf is lists.index_of for a list, or strings.find for text)");
    ERR(rl_fail_undefined(&cx, "startsWith", 0, NULL, NULL), "'startsWith' is not defined (startsWith is strings.starts_with, from std/strings)");
    ERR(rl_fail_undefined(&cx, "endsWith", 0, NULL, NULL), "'endsWith' is not defined (endsWith is strings.ends_with, from std/strings)");
    ERR(rl_fail_undefined(&cx, "toUpperCase", 0, NULL, NULL), "'toUpperCase' is not defined (toUpperCase is strings.upper, from std/strings)");
    ERR(rl_fail_undefined(&cx, "toLowerCase", 0, NULL, NULL), "'toLowerCase' is not defined (toLowerCase is strings.lower, from std/strings)");
    ERR(rl_fail_undefined(&cx, "parseFloat", 0, NULL, NULL), "'parseFloat' is not defined (turn text into a number with num(text) or float(text))");
    ERR(rl_fail_undefined(&cx, "Object", 0, NULL, NULL), "'Object' is not defined (a map is written with braces around key: value pairs)");
    ERR(rl_fail_undefined(&cx, "Array", 0, NULL, NULL), "'Array' is not defined (a list is written with square brackets around the items)");
    ERR(rl_fail_undefined(&cx, "dict", 0, NULL, NULL), "'dict' is not defined (a map is written with braces around key: value pairs)");
    ERR(rl_fail_undefined(&cx, "random", 0, NULL, NULL), "'random' is not defined (random numbers are in std/random; add 'use std/random' first)");
    ERR(rl_fail_undefined(&cx, "strings", 0, NULL, NULL), "'strings' is not defined (text helpers are in std/strings; add 'use std/strings' first)");
    ERR(rl_fail_undefined(&cx, "lists", 0, NULL, NULL), "'lists' is not defined (list helpers are in std/lists; add 'use std/lists' first)");
    ERR(rl_fail_undefined(&cx, "time", 0, NULL, NULL), "'time' is not defined (clocks and dates are in std/time; add 'use std/time' first)");
    ERR(rl_fail_undefined(&cx, "substring", 0, NULL, NULL), "'substring' is not defined (part of a text is slice(text, start, end))");
    ERR(rl_fail_undefined(&cx, "forEach", 0, NULL, NULL), "'forEach' is not defined (loops are written 'for name in list')");
    ERR(rl_fail_undefined(&cx, "values", 0, NULL, NULL), "'values' is not defined (values is maps.values, from std/maps)");
    ERR(rl_fail_undefined(&cx, "items", 0, NULL, NULL), "'items' is not defined (items is maps.items, from std/maps)");
    ERR(rl_fail_undefined(&cx, "unshift", 0, NULL, NULL), "'unshift' is not defined (put an item at the front with insert(list, 0, item))");
    ERR(rl_fail_undefined(&cx, "isdigit", 0, NULL, NULL), "'isdigit' is not defined (isdigit is strings.is_digits, from std/strings)");
    ERR(rl_fail_undefined(&cx, "hasOwnProperty", 0, NULL, NULL), "'hasOwnProperty' is not defined (test for a key with 'key in map')");
    ERR(rl_fail_undefined(&cx, "shift", 0, NULL, NULL), "'shift' is not defined (take the first item with remove(list, 0))");
    ERR(rl_fail_undefined(&cx, "eval", 0, NULL, NULL), "'eval' is not defined (Relic has no eval)");
    ERR(rl_fail_undefined(&cx, "set", 0, NULL, NULL), "'set' is not defined (Relic has no set type; use a list, or a map of keys)");
    ERR(rl_fail_undefined(&cx, "sleep", 0, NULL, NULL), "'sleep' is not defined (sleep is time.sleep, from std/time)");
    ERR(rl_fail_undefined(&cx, "getenv", 0, NULL, NULL), "'getenv' is not defined (environment variables are os.env, from std/os)");
    ERR(rl_fail_undefined(&cx, "isNaN", 0, NULL, NULL), "'isNaN' is not defined (isNaN is math.is_nan, from std/math)");
    ERR(rl_fail_undefined(&cx, "unwrap", 0, NULL, NULL), "'unwrap' is not defined (unwrap is result.unwrap, from std/result)");
    ERR(rl_fail_undefined(&cx, "flatten", 0, NULL, NULL), "'flatten' is not defined (flatten is lists.flatten, from std/lists)");
    ERR(rl_fail_undefined(&cx, "median", 0, NULL, NULL), "'median' is not defined (median is lists.median, from std/lists)");
    ERR(rl_fail_undefined(&cx, "padStart", 0, NULL, NULL), "'padStart' is not defined (padStart is strings.pad_left, from std/strings)");
    ERR(rl_fail_undefined(&cx, "startswith", 0, NULL, NULL), "'startswith' is not defined (startswith is strings.starts_with, from std/strings)");
    ERR(rl_fail_undefined(&cx, "basename", 0, NULL, NULL), "'basename' is not defined (basename is paths.base, from std/paths)");
    ERR(rl_fail_undefined(&cx, "loads", 0, NULL, NULL), "'loads' is not defined (parse JSON with json.decode, from std/json)");
    ERR(rl_fail_undefined(&cx, "dumps", 0, NULL, NULL), "'dumps' is not defined (write JSON with json.encode, from std/json)");
    ERR(rl_fail_undefined(&cx, "read_file", 0, NULL, NULL), "'read_file' is not defined (read a file with files.read, from std/files)");
    ERR(rl_fail_undefined(&cx, "listdir", 0, NULL, NULL), "'listdir' is not defined (list a folder with files.list, from std/files)");
    ERR(rl_fail_undefined(&cx, "mkdir", 0, NULL, NULL), "'mkdir' is not defined (mkdir is files.make_dir, from std/files)");
    ERR(rl_fail_undefined(&cx, "getcwd", 0, NULL, NULL), "'getcwd' is not defined (getcwd is os.cwd, from std/os)");
    ERR(rl_fail_undefined(&cx, "files", 0, NULL, NULL), "'files' is not defined (file helpers are in std/files; add 'use std/files' first)");
    ERR(rl_fail_undefined(&cx, "maps", 0, NULL, NULL), "'maps' is not defined (map helpers are in std/maps; add 'use std/maps' first)");
    ERR(rl_fail_undefined(&cx, "paths", 0, NULL, NULL), "'paths' is not defined (path helpers are in std/paths; add 'use std/paths' first)");
    ERR(rl_fail_undefined(&cx, "graphics", 0, NULL, NULL), "'graphics' is not defined (drawing helpers are in std/graphics; add 'use std/graphics' first)");
    ERR(rl_fail_undefined(&cx, "result", 0, NULL, NULL), "'result' is not defined (ok and err helpers are in std/result; add 'use std/result' first)");
    ERR(rl_fail_undefined(&cx, "vfs", 0, NULL, NULL), "'vfs' is not defined (a virtual file tree is in std/vfs; add 'use std/vfs' first)");
    ERR(rl_fail_undefined(&cx, "hasattr", 0, NULL, NULL), "'hasattr' is not defined (test for a key with 'key in map')");
    ERR(rl_fail_undefined(&cx, "panic", 0, NULL, NULL), "'panic' is not defined (raise an error with fail(message))");
    ERR(rl_fail_undefined(&cx, "isFinite", 0, NULL, NULL), "'isFinite' is not defined (isFinite is math.is_finite, from std/math)");
    ERR(rl_fail_undefined(&cx, "raw_input", 0, NULL, NULL), "'raw_input' is not defined (read a line with os.prompt, from std/os)");
    ERR(rl_fail_undefined(&cx, "capitalize", 0, NULL, NULL), "'capitalize' is not defined (capitalize is strings.capitalize, from std/strings)");
    ERR(rl_fail_undefined(&cx, "factorial", 0, NULL, NULL), "'factorial' is not defined (factorial is math.factorial, from std/math)");
    ERR(rl_fail_undefined(&cx, "product", 0, NULL, NULL), "'product' is not defined (product is lists.product, from std/lists)");
    ERR(rl_fail_undefined(&cx, "unique", 0, NULL, NULL), "'unique' is not defined (unique is lists.unique, from std/lists)");
    ERR(rl_fail_undefined(&cx, "concat", 0, NULL, NULL), "'concat' is not defined (concat is lists.concat, from std/lists)");
    ERR(rl_fail_undefined(&cx, "encode", 0, NULL, NULL), "'encode' is not defined (encode is json.encode, from std/json)");
    ERR(rl_fail_undefined(&cx, "decode", 0, NULL, NULL), "'decode' is not defined (decode is json.decode, from std/json)");
    ERR(rl_fail_undefined(&cx, "now", 0, NULL, NULL), "'now' is not defined (now is time.now, from std/time)");
    ERR(rl_fail_undefined(&cx, "clock", 0, NULL, NULL), "'clock' is not defined (clock is time.clock, from std/time)");
    ERR(rl_fail_undefined(&cx, "os", 0, NULL, NULL), "'os' is not defined (process and environment helpers are in std/os; add 'use std/os' first)");
    ERR(rl_fail_undefined(&cx, "csv", 0, NULL, NULL), "'csv' is not defined (CSV helpers are in std/csv; add 'use std/csv' first)");
    ERR(rl_fail_undefined(&cx, "io", 0, NULL, NULL), "'io' is not defined (file copy and line helpers are in std/io; add 'use std/io' first)");
    ERR(rl_fail_undefined(&cx, "all", 0, NULL, NULL), "'all' is not defined (all is lists.all, from std/lists)");
    ERR(rl_fail_undefined(&cx, "any", 0, NULL, NULL), "'any' is not defined (any is lists.any, from std/lists)");
    ERR(rl_fail_undefined(&cx, "log", 0, NULL, NULL), "'log' is not defined (log is math.log, from std/math)");
    ERR(rl_fail_undefined(&cx, "sin", 0, NULL, NULL), "'sin' is not defined (sin is math.sin, from std/math)");
    ERR(rl_fail_undefined(&cx, "cos", 0, NULL, NULL), "'cos' is not defined (cos is math.cos, from std/math)");
    ERR(rl_fail_undefined(&cx, "exp", 0, NULL, NULL), "'exp' is not defined (exp is math.exp, from std/math)");
    ERR(rl_fail_undefined(&cx, "sys", 0, NULL, NULL), "'sys' is not defined (process and environment helpers are in std/os; add 'use std/os' first)");
    ERR(rl_fail_undefined(&cx, "hex", 0, NULL, NULL), "'hex' is not defined (hex is math.hex, from std/math)");
    ERR(rl_fail_undefined(&cx, "clamp", 0, NULL, NULL), "'clamp' is not defined (clamp is math.clamp, from std/math)");
    ERR(rl_fail_undefined(&cx, "lcm", 0, NULL, NULL), "'lcm' is not defined (lcm is math.lcm, from std/math)");
    ERR(rl_fail_undefined(&cx, "lerp", 0, NULL, NULL), "'lerp' is not defined (lerp is math.lerp, from std/math)");
    ERR(rl_fail_undefined(&cx, "hypot", 0, NULL, NULL), "'hypot' is not defined (hypot is math.hypot, from std/math)");
    ERR(rl_fail_undefined(&cx, "radians", 0, NULL, NULL), "'radians' is not defined (radians is math.radians, from std/math)");
    ERR(rl_fail_undefined(&cx, "degrees", 0, NULL, NULL), "'degrees' is not defined (degrees is math.degrees, from std/math)");
    ERR(rl_fail_undefined(&cx, "is_prime", 0, NULL, NULL), "'is_prime' is not defined (is_prime is math.is_prime, from std/math)");
    ERR(rl_fail_undefined(&cx, "log10", 0, NULL, NULL), "'log10' is not defined (log10 is math.log10, from std/math)");
    ERR(rl_fail_undefined(&cx, "getattr", 0, NULL, NULL), "'getattr' is not defined (read a key with map[key], or maps.get(map, key))");
    ERR(rl_fail_undefined(&cx, "endswith", 0, NULL, NULL), "'endswith' is not defined (endswith is strings.ends_with, from std/strings)");
    ERR(rl_fail_undefined(&cx, "isalnum", 0, NULL, NULL), "'isalnum' is not defined (isalnum is strings.is_alnum, from std/strings)");
    ERR(rl_fail_undefined(&cx, "isalpha", 0, NULL, NULL), "'isalpha' is not defined (isalpha is strings.is_alpha, from std/strings)");
    ERR(rl_fail_undefined(&cx, "isspace", 0, NULL, NULL), "'isspace' is not defined (isspace is strings.is_space, from std/strings)");
    ERR(rl_fail_undefined(&cx, "lstrip", 0, NULL, NULL), "'lstrip' is not defined (lstrip is strings.trim_start, from std/strings)");
    ERR(rl_fail_undefined(&cx, "rstrip", 0, NULL, NULL), "'rstrip' is not defined (rstrip is strings.trim_end, from std/strings)");
    ERR(rl_fail_undefined(&cx, "dirname", 0, NULL, NULL), "'dirname' is not defined (dirname is paths.dir, from std/paths)");
    ERR(rl_fail_undefined(&cx, "splitext", 0, NULL, NULL), "'splitext' is not defined (splitext is paths.split_ext, from std/paths)");
    ERR(rl_fail_undefined(&cx, "joinpath", 0, NULL, NULL), "'joinpath' is not defined (join paths with paths.join, from std/paths)");
    ERR(rl_fail_undefined(&cx, "exists", 0, NULL, NULL), "'exists' is not defined (exists is files.exists, from std/files)");
    ERR(rl_fail_undefined(&cx, "copy", 0, NULL, NULL), "'copy' is not defined (copy is lists.copy for a list, or io.copy for a file)");
    ERR(rl_fail_undefined(&cx, "today", 0, NULL, NULL), "'today' is not defined (clocks and dates are in std/time; add 'use std/time' first)");
    ERR(rl_fail_undefined(&cx, "environ", 0, NULL, NULL), "'environ' is not defined (environment variables are os.env, from std/os)");
    ERR(rl_fail_undefined(&cx, "padEnd", 0, NULL, NULL), "'padEnd' is not defined (padEnd is strings.pad_right, from std/strings)");
    ERR(rl_fail_undefined(&cx, "findIndex", 0, NULL, NULL), "'findIndex' is not defined (findIndex is lists.find_index, from std/lists)");
    ERR(rl_fail_undefined(&cx, "lastIndexOf", 0, NULL, NULL), "'lastIndexOf' is not defined (lastIndexOf is strings.find_last, from std/strings)");
    ERR(rl_fail_undefined(&cx, "charAt", 0, NULL, NULL), "'charAt' is not defined (a character is slice(text, i, i + 1))");
    ERR(rl_fail_undefined(&cx, "substr", 0, NULL, NULL), "'substr' is not defined (part of a text is slice(text, start, end))");
    ERR(rl_fail_undefined(&cx, "Exception", 0, NULL, NULL), "'Exception' is not defined (raise an error with fail(message))");
    ERR(rl_fail_undefined(&cx, "new", 0, NULL, NULL), "'new' is not defined (Relic has no new; call a function to make a value)");
    ERR(rl_fail_undefined(&cx, "delete", 0, NULL, NULL), "'delete' is not defined (remove a list item with remove(list, index), or a map key with remove(map, key))");
    ERR(rl_fail_undefined(&cx, "yield", 0, NULL, NULL), "'yield' is not defined (Relic has no generators)");
    ERR(rl_fail_undefined(&cx, "async", 0, NULL, NULL), "'async' is not defined (Relic has no async)");
    /* string interpolation joins shown values */
    parts[0] = T("n=");
    parts[1] = rl_int(3);
    parts[2] = T("!");
    rl_interp(3, parts, &r);
    SHOW(r, "n=3!");
    CHECK(unset.k == RL_UNSET);

    /* a compiled module: names are its scope's slots, unset ones not there yet */
    {
        static const char *const nm[2] = {"pi", "later"};
        rl_scope *sc = rl_scope_new(NULL, 2);
        rl_value m = rl_module_scoped("geo", sc, 2, nm), f, list_fn, arg;
        sc->slots[0] = rl_float(3.5);
        CHECK(rl_field(&cx, m, "pi", &r) == RL_OK && r.u.f == 3.5);
        ERR(rl_field(&cx, m, "later", &r), "module 'geo' has no 'later' (yet)");
        ERR(rl_field(&cx, m, "_x", &r), "'_x' is private to module 'geo'");
        SHOW(rl_retain(m), "<module geo>");
        rl_scope_release(sc);
        rl_release(m);

        /* the std boundary: a host_ error inside std/files' list() gets the
           std name, and the position is cleared for the caller to set */
        f = rl_fun_std(rl_fun_new("list", NULL, 1, NULL), "files");
        rl_builtin("host_list_dir", &list_fn);
        arg = S("no_such_dir_rl");
        CHECK(rl_call(&cx, list_fn, 1, &arg, &r) == RL_ERR);
        rl_at3(&cx, "/std/files.relic", 1, 4, 5, 4, 5, 4, 5);
        rl_std_boundary(&cx, f);
        CHECK(cx.err_line == 0);
        rl_at3(&cx, "main.relic", 0, 2, 7, 2, 7, 2, 7);
        CHECK(rl_catch(&cx, &r));
        SHOW(r, "{message: \"files.list(): cannot list no_such_dir_rl\", line: 2, col: 7}");
        /* an error from user code (not in std) is left alone */
        CHECK(rl_fail(&cx, "boom") == RL_ERR);
        rl_at3(&cx, "main.relic", 0, 9, 1, 9, 1, 9, 1);
        rl_std_boundary(&cx, f);
        CHECK(rl_catch(&cx, &r));
        SHOW(r, "{message: \"boom\", line: 9, col: 1}");
        rl_release(arg);
        rl_release(list_fn);
        rl_release(f);
    }

    /* A finished module drops "(yet)" and suggests a close member. */
    {
        static const char *const nm[2] = {"pi", "later"};
        rl_scope *sc = rl_scope_new(NULL, 2);
        rl_value m = rl_module_scoped("geo", sc, 2, nm);
        sc->slots[0] = rl_float(3.5);
        sc->slots[1] = rl_int(1);
        rl_module_mark_ready(m);
        ERR(rl_field(&cx, m, "latre", &r), "module 'geo' has no 'latre' (did you mean 'later'?)");
        ERR(rl_field(&cx, m, "nope", &r), "module 'geo' has no 'nope'");
        rl_scope_release(sc);
        rl_release(m);
    }
    /* Method-style calls name the built-in or std function. */
    {
        rl_value list = rl_list_new(0), text = S("  "), row = rl_map_new(), out;
        ERR(rl_method(&cx, list, "append", "required, \"owner\"", &out),
            "cannot read a field of a list (write append(required, \"owner\"))");
        ERR(rl_method(&cx, list, "size", "xs", &out), "cannot read a field of a list");
        ERR(rl_method(&cx, text, "trim", "s", &out),
            "cannot read a field of a string (write strings.trim(s))");
        ERR(rl_method(&cx, row, "keys", "m", &out), "map has no key 'keys' (write keys(m))");
        ERR(rl_method(&cx, list, "median", "xs", &out), "cannot read a field of a list (write lists.median(xs))");
        ERR(rl_method(&cx, list, "scan", "xs, add, 0", &out), "cannot read a field of a list (write lists.scan(xs, add, 0))");
        ERR(rl_method(&cx, list, "union", "xs, [2, 3]", &out), "cannot read a field of a list (write lists.union(xs, [2, 3]))");
        ERR(rl_method(&cx, list, "intersect", "xs, [2, 3]", &out), "cannot read a field of a list (write lists.intersect(xs, [2, 3]))");
        ERR(rl_method(&cx, list, "difference", "xs, [2]", &out), "cannot read a field of a list (write lists.difference(xs, [2]))");
        ERR(rl_method(&cx, list, "take_while", "xs, pos", &out), "cannot read a field of a list (write lists.take_while(xs, pos))");
        ERR(rl_method(&cx, list, "drop_while", "xs, pos", &out), "cannot read a field of a list (write lists.drop_while(xs, pos))");
        ERR(rl_method(&cx, list, "unique_by", "xs, ident", &out), "cannot read a field of a list (write lists.unique_by(xs, ident))");
        ERR(rl_method(&cx, list, "bisect", "xs, 2", &out), "cannot read a field of a list (write lists.bisect(xs, 2))");
        ERR(rl_method(&cx, list, "insert_sorted", "xs, 2", &out), "cannot read a field of a list (write lists.insert_sorted(xs, 2))");
        ERR(rl_method(&cx, list, "enumerate", "xs", &out), "cannot read a field of a list (write lists.enumerate(xs))");
        ERR(rl_method(&cx, list, "concat", "xs", &out), "cannot read a field of a list (write lists.concat(xs))");
        ERR(rl_method(&cx, list, "intersperse", "xs, 0", &out), "cannot read a field of a list (write lists.intersperse(xs, 0))");
        ERR(rl_method(&cx, list, "compact", "xs", &out), "cannot read a field of a list (write lists.compact(xs))");
        ERR(rl_method(&cx, list, "reject", "xs, pos", &out), "cannot read a field of a list (write lists.reject(xs, pos))");
        ERR(rl_method(&cx, list, "find_last", "xs, pos", &out), "cannot read a field of a list (write lists.find_last(xs, pos))");
        ERR(rl_method(&cx, list, "count_if", "xs, pos", &out), "cannot read a field of a list (write lists.count_if(xs, pos))");
        ERR(rl_method(&cx, list, "without", "xs, 1", &out), "cannot read a field of a list (write lists.without(xs, 1))");
        ERR(rl_method(&cx, list, "dedupe", "xs", &out), "cannot read a field of a list (write lists.dedupe(xs))");
        ERR(rl_method(&cx, list, "split_at", "xs, 1", &out), "cannot read a field of a list (write lists.split_at(xs, 1))");
        ERR(rl_method(&cx, list, "take_last", "xs, 2", &out), "cannot read a field of a list (write lists.take_last(xs, 2))");
        ERR(rl_method(&cx, list, "drop_last", "xs, 1", &out), "cannot read a field of a list (write lists.drop_last(xs, 1))");
        ERR(rl_method(&cx, list, "flat_map", "xs, box", &out), "cannot read a field of a list (write lists.flat_map(xs, box))");
        ERR(rl_method(&cx, text, "title", "s", &out), "cannot read a field of a string (write strings.title(s))");
        ERR(rl_method(&cx, text, "zfill", "s, 3", &out), "cannot read a field of a string (write strings.zfill(s, 3))");
        ERR(rl_method(&cx, text, "is_blank", "s", &out), "cannot read a field of a string (write strings.is_blank(s))");
        ERR(rl_method(&cx, text, "swapcase", "s", &out), "cannot read a field of a string (write strings.swapcase(s))");
        ERR(rl_method(&cx, text, "is_alnum", "s", &out), "cannot read a field of a string (write strings.is_alnum(s))");
        ERR(rl_method(&cx, text, "trim_chars", "s, \"*\"", &out), "cannot read a field of a string (write strings.trim_chars(s, \"*\"))");
        ERR(rl_method(&cx, text, "indent", "s, \"  \"", &out), "cannot read a field of a string (write strings.indent(s, \"  \"))");
        ERR(rl_method(&cx, text, "dedent", "s", &out), "cannot read a field of a string (write strings.dedent(s))");
        ERR(rl_method(&cx, text, "wrap", "s, 4", &out), "cannot read a field of a string (write strings.wrap(s, 4))");
        ERR(rl_method(&cx, text, "rot13", "s", &out), "cannot read a field of a string (write strings.rot13(s))");
        ERR(rl_method(&cx, text, "is_ascii", "s", &out), "cannot read a field of a string (write strings.is_ascii(s))");
        ERR(rl_method(&cx, text, "quote", "s", &out), "cannot read a field of a string (write strings.quote(s))");
        ERR(rl_method(&cx, row, "with", "row, \"b\", 2", &out), "map has no key 'with' (write maps.with(row, \"b\", 2))");
        ERR(rl_method(&cx, row, "without", "row, \"a\"", &out), "map has no key 'without' (write maps.without(row, \"a\"))");
        ERR(rl_method(&cx, text, "rpartition", "s, \"-\"", &out), "cannot read a field of a string (write strings.rpartition(s, \"-\"))");
        ERR(rl_method(&cx, text, "expand_tabs", "s, 4", &out), "cannot read a field of a string (write strings.expand_tabs(s, 4))");
        ERR(rl_method(&cx, text, "squeeze", "s, \" \"", &out), "cannot read a field of a string (write strings.squeeze(s, \" \"))");
        ERR(rl_method(&cx, text, "slug", "s", &out), "cannot read a field of a string (write strings.slug(s))");
        ERR(rl_method(&cx, text, "ensure_prefix", "s, \"/\"", &out), "cannot read a field of a string (write strings.ensure_prefix(s, \"/\"))");
        ERR(rl_method(&cx, text, "ensure_suffix", "s, \"/\"", &out), "cannot read a field of a string (write strings.ensure_suffix(s, \"/\"))");
        ERR(rl_method(&cx, text, "camel_case", "s", &out), "cannot read a field of a string (write strings.camel_case(s))");
        ERR(rl_method(&cx, text, "snake_case", "s", &out), "cannot read a field of a string (write strings.snake_case(s))");
        ERR(rl_method(&cx, text, "kebab_case", "s", &out), "cannot read a field of a string (write strings.kebab_case(s))");
        ERR(rl_method(&cx, text, "find_all", "s, \"a\"", &out), "cannot read a field of a string (write strings.find_all(s, \"a\"))");
        ERR(rl_method(&cx, text, "replace_last", "s, \"a\", \"x\"", &out), "cannot read a field of a string (write strings.replace_last(s, \"a\", \"x\"))");
        ERR(rl_method(&cx, text, "between", "s, \"[\", \"]\"", &out), "cannot read a field of a string (write strings.between(s, \"[\", \"]\"))");
        ERR(rl_method(&cx, text, "initials", "s", &out), "cannot read a field of a string (write strings.initials(s))");
        ERR(rl_method(&cx, text, "reverse_words", "s", &out), "cannot read a field of a string (write strings.reverse_words(s))");
        ERR(rl_method(&cx, text, "mask", "s, 2, \"*\"", &out), "cannot read a field of a string (write strings.mask(s, 2, \"*\"))");
        ERR(rl_method(&cx, text, "edit_distance", "s, \"hat\"", &out), "cannot read a field of a string (write strings.edit_distance(s, \"hat\"))");
        ERR(rl_method(&cx, text, "hamming", "s, \"hat\"", &out), "cannot read a field of a string (write strings.hamming(s, \"hat\"))");
        ERR(rl_method(&cx, text, "char_counts", "s", &out), "cannot read a field of a string (write strings.char_counts(s))");
        ERR(rl_method(&cx, text, "starts_with_any", "s, [\"a\", \"b\"]", &out), "cannot read a field of a string (write strings.starts_with_any(s, [\"a\", \"b\"]))");
        ERR(rl_method(&cx, text, "ends_with_any", "s, [\"b\", \"c\"]", &out), "cannot read a field of a string (write strings.ends_with_any(s, [\"b\", \"c\"]))");
        ERR(rl_method(&cx, text, "insert_at", "s, 1, \"-\"", &out), "cannot read a field of a string (write strings.insert_at(s, 1, \"-\"))");
        ERR(rl_method(&cx, text, "is_int", "s", &out), "cannot read a field of a string (write strings.is_int(s))");
        ERR(rl_method(&cx, text, "is_hex", "s", &out), "cannot read a field of a string (write strings.is_hex(s))");
        ERR(rl_method(&cx, text, "splitn", "s, \",\", 2", &out), "cannot read a field of a string (write strings.splitn(s, \",\", 2))");
        ERR(rl_method(&cx, row, "omit", "row, [\"a\"]", &out), "map has no key 'omit' (write maps.omit(row, [\"a\"]))");
        ERR(rl_method(&cx, row, "compact", "row", &out), "map has no key 'compact' (write maps.compact(row))");
        ERR(rl_method(&cx, row, "map_keys", "row, upper", &out), "map has no key 'map_keys' (write maps.map_keys(row, upper))");
        ERR(rl_method(&cx, row, "rename", "row, \"a\", \"b\"", &out), "map has no key 'rename' (write maps.rename(row, \"a\", \"b\"))");
        /* 80 characters of call text stay whole. One past that, and a cut on a
         * non-ASCII character, keep 80 and add "...". */
        ERR(rl_method(&cx, list, "append", "xs, \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"", &out),
            "cannot read a field of a list (write append(xs, \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"))");
        ERR(rl_method(&cx, list, "append", "xs, \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"", &out),
            "cannot read a field of a list (write append(xs, \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"...)");
        ERR(rl_method(&cx, list, "append", "xs, \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaézz\"", &out),
            "cannot read a field of a list (write append(xs, \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaé...)");
        CHECK(rl_set_field(&cx, row, "keys", rl_int(7)) == RL_OK);
        CHECK(rl_method(&cx, row, "keys", "m", &out) == RL_OK && out.k == RL_INT && out.u.i == 7);
        rl_release(out);
        rl_release(list);
        rl_release(text);
        rl_release(row);
    }
}

/* The high-DPI math (src/builtins/gfx_scale.h). Headless SDL always has a
 * scale of 1, so the other scales are checked here. */
static void test_gfx_scale(void) {
    CHECK(gfx_scale_of(1600, 800) == 2.0);
    CHECK(gfx_scale_of(1500, 1000) == 1.5);
    CHECK(gfx_scale_of(800, 800) == 1.0);
    CHECK(gfx_scale_of(0, 800) == 1.0 && gfx_scale_of(800, 0) == 1.0);
    CHECK(gfx_font_pixels(18, 1.0) == 18);
    CHECK(gfx_font_pixels(18, 2.0) == 36);
    CHECK(gfx_font_pixels(18, 1.5) == 27);
    CHECK(gfx_font_pixels(7, 1.25) == 9);      /* 8.75 rounds to 9 */
    CHECK(gfx_font_pixels(1, 0.25) == 1);      /* never below 1 */
    CHECK(gfx_units_up(10, 1.0) == 10);
    CHECK(gfx_units_up(36, 2.0) == 18);
    CHECK(gfx_units_up(27, 1.5) == 18);
    CHECK(gfx_units_up(25, 1.5) == 17);        /* 16.67 rounds up */
    CHECK(gfx_units_up(0, 2.0) == 0);
}

/* The small public calls the other tests only reach through built-ins:
 * type names, repr against show, fields, range starts and error strings. */
static void test_small_api(void) {
    rl_value r, l = rl_list_new(0), m = rl_map_new();
    CHECK(strcmp(rl_type_name(rl_int(1)), "int") == 0);
    CHECK(strcmp(rl_type_name(rl_float(1)), "float") == 0);
    CHECK(strcmp(rl_type_name(rl_none()), "none") == 0);
    CHECK(strcmp(rl_type_name(rl_bool(0)), "bool") == 0);
    CHECK(strcmp(rl_type_name(l), "list") == 0);
    CHECK(strcmp(rl_type_name(m), "map") == 0);
    CHECK(strcmp(rl_type_name(T("a")), "string") == 0);
    CHECK(strcmp(rl_a_type(rl_int(1)), "an int") == 0);
    CHECK(strcmp(rl_a_type(rl_float(1)), "a float") == 0);
    CHECK(strcmp(rl_a_type(rl_none()), "a none") == 0);
    CHECK(strcmp(rl_a_type(l), "a list") == 0);
    CHECK(strcmp(rl_a_type(T("a")), "a string") == 0);

    /* show prints a string as it is, repr quotes it (as inside a list) */
    SHOW(rl_show(T("a\"b")), "a\"b");
    SHOW(rl_repr(T("a\"b")), "\"a\\\"b\"");
    SHOW(rl_repr(rl_int(5)), "5");

    /* fields on a map; none anywhere else */
    CHECK(rl_set_field(&cx, m, "k", rl_int(1)) == RL_OK);
    CHECK(rl_set_field(&cx, m, "k", rl_int(2)) == RL_OK);   /* replaces */
    SHOW(rl_retain(m), "{k: 2}");
    ERR(rl_set_field(&cx, rl_int(5), "k", rl_int(1)), "cannot set a field on an int");
    ERR(rl_set_field(&cx, l, "k", rl_int(1)), "cannot set a field on a list");
    ERR(rl_set_field(&cx, T("s"), "k", rl_int(1)), "cannot set a field on a string");
    {
        rl_value mod = rl_module_new("m");
        ERR(rl_set_field(&cx, mod, "k", rl_int(1)),
            "cannot change a module's names from outside; give it a function that does it");
        ERR(rl_field(&cx, mod, "k", &r), "module 'm' has no 'k' (yet)");
        rl_release(mod);
    }

    /* a range start is checked on its own (the for loop does it first) */
    CHECK(rl_range_start(&cx, rl_int(3)) == RL_OK);
    CHECK(rl_range_start(&cx, rl_float(3.0)) == RL_OK);
    ERR(rl_range_start(&cx, rl_float(1.5)), "range start must be a whole number");
    ERR(rl_range_start(&cx, T("a")), "range start must be a number, got string");

    /* the number reader, called directly */
    CHECK(rl_parse_num(&cx, "12", 2, &r) == RL_OK && r.k == RL_INT && r.u.i == 12);
    CHECK(rl_parse_num(&cx, "-7", 2, &r) == RL_OK && r.k == RL_INT && r.u.i == -7);
    CHECK(rl_parse_num(&cx, "1.5", 3, &r) == RL_OK && r.k == RL_FLOAT && r.u.f == 1.5);
    ERR(rl_parse_num(&cx, "12abc", 5, &r), "not a number: \"12abc\"");
    ERR(rl_parse_num(&cx, "", 0, &r), "not a number: \"\"");

    /* an error made from a string object */
    {
        rl_value msg = S("made by hand");
        CHECK(rl_fail_str(&cx, (rl_str *)msg.u.o) == RL_ERR);
        rl_release(msg);
        ERR(RL_ERR, "made by hand");
    }

    /* rl_obj_value wraps an object the caller owns */
    {
        rl_value s = rl_str_c("wrapped");
        rl_value w = rl_obj_value((rl_obj *)s.u.o);
        CHECK(w.k == s.k && w.u.o == s.u.o);
        SHOW(rl_retain(w), "wrapped");
        rl_release(w);   /* the one reference, s was not retained for it */
    }
    rl_release(l);
    rl_release(m);
    drop_temps();
}

/* Operator errors and the small helpers generated code leans on. The
 * messages are the host's (checked against `relic` 1.0.25). */
static void test_operator_errors(void) {
    rl_value r, l = rl_list_new(0), m = rl_map_new(), none = rl_none();
    int truth = -1;
    push(l, rl_int(1));

    ERR(rl_not(&cx, rl_int(1), &r), "'not' needs true or false, got int");
    CHECK(rl_not(&cx, rl_bool(0), &r) == RL_OK && r.k == RL_BOOL && r.u.b == 1);
    CHECK(rl_not(&cx, rl_bool(1), &r) == RL_OK && r.k == RL_BOOL && r.u.b == 0);

    ERR(rl_sub(&cx, rl_int(1), T("a"), &r), "cannot subtract an int and a string");
    ERR(rl_sub(&cx, T("a"), rl_int(1), &r), "cannot subtract a string and an int");
    ERR(rl_sub(&cx, rl_int(1), none, &r), "cannot subtract an int and a none");
    ERR(rl_sub(&cx, rl_float(2.5), l, &r), "cannot subtract a float and a list");
    ERR(rl_mul(&cx, rl_int(1), T("a"), &r), "cannot multiply an int and a string");
    ERR(rl_mul(&cx, l, rl_int(2), &r), "cannot multiply a list and an int");
    ERR(rl_neg(&cx, none, &r), "cannot negate a none");
    ERR(rl_neg(&cx, T("a"), &r), "cannot negate a string");
    ERR(rl_mod(&cx, rl_int(5), rl_int(0), &r), "division by zero");
    ERR(rl_mod(&cx, rl_int(5), rl_float(0.0), &r), "division by zero");
    ERR(rl_div(&cx, rl_float(5.0), rl_int(0), &r), "division by zero");

    ERR(rl_compare(&cx, "<", none, rl_int(1), &r), "cannot compare a none and an int");
    ERR(rl_compare(&cx, "<=", l, l, &r), "cannot compare a list and a list");
    ERR(rl_compare(&cx, ">=", rl_int(1), T("a"), &r), "cannot compare an int and a string");
    ERR(rl_compare(&cx, ">", m, m, &r), "cannot compare a map and a map");
    ERR(rl_compare(&cx, "<", rl_bool(1), rl_bool(0), &r), "cannot compare a bool and a bool");
    CHECK(rl_compare(&cx, "<", rl_int(1), rl_float(1.5), &r) == RL_OK && r.u.b == 1);
    CHECK(rl_compare(&cx, ">=", T("b"), T("a"), &r) == RL_OK && r.u.b == 1);
    CHECK(rl_compare(&cx, "<", T("B"), T("a"), &r) == RL_OK && r.u.b == 1);   /* by code point */

    /* NaN is unordered: < <= > >= are all false, including <= and >= and an int. */
    {
        rl_value nan = rl_float(NAN);
        CHECK(rl_compare(&cx, "<", nan, nan, &r) == RL_OK && r.u.b == 0);
        CHECK(rl_compare(&cx, "<=", nan, nan, &r) == RL_OK && r.u.b == 0);
        CHECK(rl_compare(&cx, ">", nan, nan, &r) == RL_OK && r.u.b == 0);
        CHECK(rl_compare(&cx, ">=", nan, nan, &r) == RL_OK && r.u.b == 0);
        CHECK(rl_compare(&cx, "<=", nan, rl_int(1), &r) == RL_OK && r.u.b == 0);
        CHECK(rl_compare(&cx, ">=", rl_int(1), nan, &r) == RL_OK && r.u.b == 0);
        CHECK(rl_compare(&cx, "<", rl_int(0), nan, &r) == RL_OK && r.u.b == 0);
        CHECK(rl_compare(&cx, ">", nan, rl_int(-1), &r) == RL_OK && r.u.b == 0);
        CHECK(!rl_equal(nan, nan));
        CHECK(!rl_equal(nan, rl_int(1)));
        CHECK(rl_compare(&cx, "<=", rl_float(1.0), rl_int(1), &r) == RL_OK && r.u.b == 1);
        CHECK(rl_compare(&cx, ">=", rl_int(2), rl_float(1.5), &r) == RL_OK && r.u.b == 1);
    }

    /* == never fails: mixed types are just unequal, 1 == 1.0, none only equals none */
    CHECK(rl_equal(rl_int(1), rl_float(1.0)));
    CHECK(!rl_equal(T("1"), rl_int(1)));
    CHECK(rl_equal(none, none));
    CHECK(!rl_equal(none, rl_bool(0)));
    CHECK(rl_equal(T("ab"), T("ab")));
    CHECK(rl_equal(l, l));
    CHECK(!rl_equal(l, m));

    /* conditions */
    CHECK(rl_cond(&cx, rl_bool(1), "'if' condition", &truth) == RL_OK && truth == 1);
    CHECK(rl_cond(&cx, rl_bool(0), "'if' condition", &truth) == RL_OK && truth == 0);
    ERR(rl_cond(&cx, T("s"), "'if' condition", &truth), "'if' condition must be true or false, got string");
    ERR(rl_cond(&cx, none, "'while' condition", &truth), "'while' condition must be true or false, got none");

    /* a loop walks a copy of a list, the characters of a string, the keys of a map */
    CHECK(rl_loop_items(&cx, l, &r) == RL_OK && r.k == RL_LIST && r.u.o != l.u.o && L(r)->n == 1);
    rl_release(r);
    CHECK(rl_loop_items(&cx, T("hé"), &r) == RL_OK);
    SHOW(r, "[\"h\", \"é\"]");
    set(m, "k", rl_int(1));
    CHECK(rl_loop_items(&cx, m, &r) == RL_OK);
    SHOW(r, "[\"k\"]");
    ERR(rl_loop_items(&cx, none, &r), "cannot loop over a none");
    ERR(rl_loop_items(&cx, rl_int(5), &r), "cannot loop over an int");

    /* hints: the message is the caller's prefix, then "<type>, got <type>" */
    CHECK(rl_check_type(&cx, "int", rl_int(1), "'n' must be") == RL_OK);
    CHECK(rl_check_type(&cx, "number", rl_float(1.5), "'n' must be") == RL_OK);
    CHECK(rl_check_type(&cx, "any", none, "'n' must be") == RL_OK);
    ERR(rl_check_type(&cx, "int", T("a"), "'n' must be"), "'n' must be int, got string");
    ERR(rl_check_type(&cx, "float", rl_int(1), "'n' must be"), "'n' must be float, got int");
    ERR(rl_check_type(&cx, "list", m, "'n' must be"), "'n' must be list, got map");

    /* removing a map key hands the value back, once */
    CHECK(rl_map_remove(M(m), "k", 1, &r) && r.k == RL_INT && r.u.i == 1);
    CHECK(!rl_map_remove(M(m), "k", 1, &r));
    SHOW(rl_retain(m), "{}");

    /* the built-in table */
    CHECK(!rl_builtin("no_such_builtin", &r));
    CHECK(rl_builtin("len", &r) && r.k == RL_FUN);
    rl_release(r);

    rl_release(l);
    rl_release(m);
    drop_temps();
}

/* Child of host_run: echoes stdin, or prints two arguments. Binary mode so a
 * NUL and a lone \n are the same on Windows as on Linux. */
static int host_run_child(int argc, char **argv) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
#endif
    if (argc >= 3 && strcmp(argv[2], "echo") == 0) {
        char buf[4096];
        size_t n;
        const char *mark;
        while ((n = fread(buf, 1, sizeof buf, stdin)) > 0) fwrite(buf, 1, n, stdout);
        mark = getenv("RELIC_OS_RUN_MARK");
        fprintf(stderr, "%s\n", mark ? mark : "");
        fflush(stdout);
        fflush(stderr);
        return 7;
    }
    if (argc >= 5 && strcmp(argv[2], "args") == 0) {
        printf("%s\n%s\n", argv[3], argv[4]);
        fflush(stdout);
        return 0;
    }
    return 9;
}

static void test_host_run(void) {
    rl_value prog, args, cwd, in, env, out, k, val;
    rl_value call_args[4];
    static const char nul[3] = {'a', 0, 'b'};
    args = rl_list_new(1);
    val = rl_str_c("relic-no-such-program-zzz");
    rl_list_push(L(args), val);
    rl_release(val);
    cwd = rl_str_c("");
    in = rl_str_c("");
    env = rl_map_new();
    call_args[0] = args;
    call_args[1] = cwd;
    call_args[2] = in;
    call_args[3] = env;
    ERR(call("host_run", 4, call_args, &out), "host_run(): cannot run relic-no-such-program-zzz");
    rl_release(args);
    args = rl_list_new(0);
    call_args[0] = args;
    ERR(call("host_run", 4, call_args, &out), "host_run(): argv must not be empty");
    rl_release(args);
    rl_release(cwd);
    rl_release(in);
    rl_release(env);

    CHECK(call("host_program", 0, NULL, &prog) == RL_OK);
    args = rl_list_new(3);
    rl_list_push(L(args), prog);
    val = rl_str_c("--host-run-child");
    rl_list_push(L(args), val);
    rl_release(val);
    val = rl_str_c("echo");
    rl_list_push(L(args), val);
    rl_release(val);
    cwd = rl_str_c("");
    in = rl_str_new(nul, 3);
    env = rl_map_new();
    k = rl_str_c("RELIC_OS_RUN_MARK");
    val = rl_str_c("yes");
    rl_map_set(M(env), (rl_str *)k.u.o, val);
    rl_release(k);
    rl_release(val);
    call_args[0] = args;
    call_args[1] = cwd;
    call_args[2] = in;
    call_args[3] = env;
    CHECK(call("host_run", 4, call_args, &out) == RL_OK);
    {
        rl_value *code = rl_map_get(M(out), "code", 4);
        rl_value *o = rl_map_get(M(out), "out", 3);
        rl_value *e = rl_map_get(M(out), "err", 3);
        rl_str *os, *es;
        CHECK(code && code->k == RL_INT && code->u.i == 7);
        os = o && o->k == RL_STR ? (rl_str *)o->u.o : NULL;
        es = e && e->k == RL_STR ? (rl_str *)e->u.o : NULL;
        CHECK(os && os->len == 3 && memcmp(os->data, nul, 3) == 0);
        CHECK(es && strcmp(es->data, "yes\n") == 0);
    }
    rl_release(out);
    rl_release(args);
    rl_release(cwd);
    rl_release(in);
    rl_release(env);

    args = rl_list_new(5);
    rl_list_push(L(args), prog);
    val = rl_str_c("--host-run-child");
    rl_list_push(L(args), val);
    rl_release(val);
    val = rl_str_c("args");
    rl_list_push(L(args), val);
    rl_release(val);
    val = rl_str_c("hello world");
    rl_list_push(L(args), val);
    rl_release(val);
    val = rl_str_c("say \"hi\"");
    rl_list_push(L(args), val);
    rl_release(val);
    cwd = rl_str_c("");
    in = rl_str_c("");
    env = rl_map_new();
    call_args[0] = args;
    call_args[1] = cwd;
    call_args[2] = in;
    call_args[3] = env;
    CHECK(call("host_run", 4, call_args, &out) == RL_OK);
    {
        rl_value *o = rl_map_get(M(out), "out", 3);
        rl_str *os = o && o->k == RL_STR ? (rl_str *)o->u.o : NULL;
        CHECK(os && strcmp(os->data, "hello world\nsay \"hi\"\n") == 0);
    }
    rl_release(out);
    rl_release(args);
    rl_release(cwd);
    rl_release(in);
    rl_release(env);
    rl_release(prog);
}

int main(int argc, char **argv) {
    char *fake[2];
    if (argc >= 3 && strcmp(argv[1], "--host-run-child") == 0) return host_run_child(argc, argv);
    fake[0] = (char *)"one";
    fake[1] = (char *)"two";
    rl_ctx_init(&cx, 2, fake);
    test_numbers();
    test_strings();
    test_string_offsets();
    test_num_parse();
    test_containers();
    test_errors_and_builtins();
    test_codegen_support();
    test_host();
    test_host_run();
    test_cycles();
    test_gfx_scale();
    test_small_api();
    test_operator_errors();
    drop_temps();
    CHECK(!cx.has_err);
    rl_ctx_free(&cx);
    CHECK(rl_live_objects() == 0);
    CHECK(rl_live_strings() == 0);
    if (rl_live_objects() || rl_live_strings())
        fprintf(stderr, "leak: %lu containers, %lu strings\n", (unsigned long)rl_live_objects(),
                (unsigned long)rl_live_strings());
    printf("%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
