#include "interp/interp.hpp"
#include "interp/ops.hpp"
#include "interp/stack.hpp"
#include "diag/diag.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

#if defined(_MSC_VER)
#define RELIC_TREE_NOINLINE __declspec(noinline)
#else
#define RELIC_TREE_NOINLINE __attribute__((noinline))
#endif

namespace relic {

Env* Env::find_env(const std::string& name) {
    for (Env* e = this; e; e = e->parent.get())
        if (e->vars.count(name)) return e;
    return nullptr;
}

void Function::trace(std::vector<GcObj*>& out) const {
    if (closure) out.push_back(closure.get());
    if (vm_scope) out.push_back(vm_scope.get());
}

Value* Env::find(const std::string& name) {
    for (Env* e = this; e; e = e->parent.get()) {
        auto it = e->vars.find(name);
        if (it != e->vars.end()) return &it->second;
    }
    return nullptr;
}

namespace {

constexpr int kMaxDepth = 800;

[[noreturn]] void fail(const Ast& at, const std::string& msg) {
    throw RuntimeError(at.line, at.col, msg);
}

// Turns a number into a whole-number index, or fails.
long long whole(const Ast& at, const Value& v, const char* what) {
    if (v.is<long long>()) return v.as<long long>();
    if (!v.is<double>()) fail(at, std::string(what) + " must be a number, got " + type_name(v));
    double d = v.as<double>();
    if (d != std::floor(d) || std::fabs(d) > 9e15)
        fail(at, std::string(what) + " must be a whole number");
    return static_cast<long long>(d);
}

size_t list_slot(const Ast& at, const Value& idx, size_t size, const char* what = "list index") {
    long long i = whole(at, idx, what);
    if (i < 0 || static_cast<size_t>(i) >= size)
        fail(at, std::string(what) + " " + std::to_string(i) + " is out of range (size " +
                     std::to_string(size) + ")");
    return static_cast<size_t>(i);
}

}  // namespace

Value op_binary(const Ast& n, const Value& a, const Value& b) {
    const std::string& op = n.text;
    auto mismatch = [&](const char* verb) -> Value {
        fail(n, std::string("cannot ") + verb + " " + a_type(a) + " and " + a_type(b));
    };
    if (op == "==") return Value(equal(a, b));
    if (op == "!=") return Value(!equal(a, b));
    if (op == "in" || op == "not in") {
        bool hit = false;
        if (b.is<std::shared_ptr<List>>()) {
            for (const auto& x : *b.as<std::shared_ptr<List>>())
                if (equal(a, x)) { hit = true; break; }
        } else if (b.is<std::shared_ptr<Map>>()) {
            if (!a.is<std::string>()) fail(n, std::string("map keys must be strings, got ") + type_name(a));
            hit = b.as<std::shared_ptr<Map>>()->has(a.as<std::string>());
        } else if (b.is<std::string>()) {
            if (!a.is<std::string>()) fail(n, "can only look for a string inside a string");
            hit = b.as<std::string>().find(a.as<std::string>()) != std::string::npos;
        } else {
            fail(n, std::string("cannot look inside ") + a_type(b));
        }
        return Value(op == "not in" ? !hit : hit);
    }
    if (op == "+") {
        if (is_num(a) && is_num(b)) return op_math(n, a, b);
        if (a.is<std::string>() && b.is<std::string>())
            return Value(a.as<std::string>() + b.as<std::string>());
        if (a.is<std::shared_ptr<List>>() && b.is<std::shared_ptr<List>>()) {
            auto l = std::make_shared<List>(*a.as<std::shared_ptr<List>>());
            for (const auto& x : *b.as<std::shared_ptr<List>>()) l->push_back(x);
            return Value(l);
        }
        return mismatch("add");
    }
    if (op == "<" || op == "<=" || op == ">" || op == ">=") {
        int c;
        if (a.is<long long>() && b.is<long long>()) {
            long long x = a.as<long long>(), y = b.as<long long>();
            c = x < y ? -1 : (x > y ? 1 : 0);
        } else if (is_num(a) && is_num(b)) {
            // IEEE ordered compares. NaN is unordered, so < <= > >= are all
            // false, including an int next to a float (the VM's float-float
            // path already does this). A three-way result would treat NaN as
            // equal and make <= and >= true.
            double x = to_num(a), y = to_num(b);
            if (op == "<") return Value(x < y);
            if (op == "<=") return Value(x <= y);
            if (op == ">") return Value(x > y);
            return Value(x >= y);
        } else if (a.is<std::string>() && b.is<std::string>()) {
            c = a.as<std::string>().compare(b.as<std::string>());
        } else {
            return mismatch("compare");
        }
        if (op == "<") return Value(c < 0);
        if (op == "<=") return Value(c <= 0);
        if (op == ">") return Value(c > 0);
        return Value(c >= 0);
    }
    if (!is_num(a) || !is_num(b)) {
        if (op == "-") return mismatch("subtract");
        if (op == "*") return mismatch("multiply");
        return mismatch("divide");
    }
    return op_math(n, a, b);
}

// + - * / % on two numbers. int with int stays int (except /, which always
// gives a float); anything with a float gives a float.
Value op_math(const Ast& n, const Value& a, const Value& b) {
    const char o = n.text[0];
    if (a.is<long long>() && b.is<long long>()) {
        long long x = a.as<long long>(), y = b.as<long long>(), r = 0;
        switch (o) {
            case '+': if (add_overflows(x, y, &r)) fail(n, "int overflow"); return Value(r);
            case '-': if (sub_overflows(x, y, &r)) fail(n, "int overflow"); return Value(r);
            case '*': if (mul_overflows(x, y, &r)) fail(n, "int overflow"); return Value(r);
            case '/':
                if (y == 0) fail(n, "division by zero");
                return Value(static_cast<double>(x) / static_cast<double>(y));
            default:
                if (y == 0) fail(n, "division by zero");
                if (y == -1) return Value(0);
                r = x % y;
                if (r != 0 && ((r < 0) != (y < 0))) r += y;  // result takes the sign of the divisor
                return Value(r);
        }
    }
    double x = to_num(a), y = to_num(b);
    switch (o) {
        case '+': return Value(x + y);
        case '-': return Value(x - y);
        case '*': return Value(x * y);
    }
    if (y == 0) fail(n, "division by zero");
    if (o == '/') return Value(x / y);
    double r = std::fmod(x, y);
    if (r != 0 && ((r < 0) != (y < 0))) r += y;
    // A zero from fmod keeps the dividend's sign, so -7.5 % 2.5 was -0.0.
    // The remainder takes the sign of the divisor, zeros included.
    else if (r == 0 && std::signbit(r) != std::signbit(y)) r = std::copysign(0.0, y);
    return Value(r);
}

Value op_number(const Ast& n) {
    if (n.text.find_first_of(".eE") != std::string::npos) {
        double d = std::strtod(n.text.c_str(), nullptr);
        if (std::isinf(d)) fail(n, "float is too large");
        return Value(d);
    }
    errno = 0;
    long long i = std::strtoll(n.text.c_str(), nullptr, 10);
    if (errno == ERANGE) fail(n, "int is too large (the limit is 9223372036854775807)");
    return Value(i);
}

Value op_unary(const Ast& n, const Value& v) {
    if (n.text == "-") {
        if (v.is<long long>()) {
            long long r;
            if (sub_overflows(0LL, v.as<long long>(), &r)) fail(n, "int overflow");
            return Value(r);
        }
        if (!v.is<double>()) fail(n, std::string("cannot negate ") + a_type(v));
        return Value(-v.as<double>());
    }
    if (!v.is<bool>()) fail(n, std::string("'not' needs true or false, got ") + type_name(v));
    return Value(!v.as<bool>());
}

static std::vector<std::string> map_keys(const Map& m) { return m.key_list(); }

// How a call's receiver and arguments are written back in a hint. The same
// rules are in selfhost/interp.relic and selfhost/cgen.relic.
static bool src_plain(const std::string& s) {
    if (s.empty()) return false;
    unsigned char c0 = static_cast<unsigned char>(s[0]);
    if (!((c0 >= 'A' && c0 <= 'Z') || (c0 >= 'a' && c0 <= 'z') || c0 == '_')) return false;
    for (unsigned char c : s)
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || (c >= '0' && c <= '9'))) return false;
    return true;
}

static std::string src_quote(const std::string& s) {
    std::string q = "\"";
    for (unsigned char c : s) {
        if (c == '\n') q += "\\n";
        else if (c == '\t') q += "\\t";
        else if (c == '"') q += "\\\"";
        else if (c == '\\') q += "\\\\";
        else q += static_cast<char>(c);
    }
    return q + "\"";
}

static bool src_atom_kind(Node k) {
    switch (k) {
        case Node::Name: case Node::Number: case Node::String:
        case Node::True: case Node::False: case Node::None:
        case Node::List: case Node::Map: case Node::Field:
        case Node::Index: case Node::Call: return true;
        default: return false;
    }
}

static std::string src_expr(const Ast& n);

static std::string src_atom(const Ast& n) {
    if (src_atom_kind(n.kind)) return src_expr(n);
    return "(" + src_expr(n) + ")";
}

static std::string src_join(const std::vector<std::unique_ptr<Ast>>& kids, size_t from) {
    std::string s;
    for (size_t i = from; i < kids.size(); ++i) {
        if (i != from) s += ", ";
        s += src_expr(*kids[i]);
    }
    return s;
}

static std::string src_expr(const Ast& n) {
    switch (n.kind) {
        case Node::Name: case Node::Number: return n.text;
        case Node::True: return "true";
        case Node::False: return "false";
        case Node::None: return "none";
        case Node::String: return src_quote(n.text);
        case Node::List: return "[" + src_join(n.kids, 0) + "]";
        case Node::Map: {
            std::string s = "{";
            for (size_t i = 0; i < n.kids.size(); ++i) {
                if (i) s += ", ";
                const std::string& key = n.kids[i]->text;
                s += src_plain(key) ? key : src_quote(key);
                s += ": ";
                s += src_expr(*n.kids[i]->kids[0]);
            }
            return s + "}";
        }
        case Node::Field: return src_atom(*n.kids[0]) + "." + n.text;
        case Node::Index: return src_atom(*n.kids[0]) + "[" + src_expr(*n.kids[1]) + "]";
        case Node::Call: return src_atom(*n.kids[0]) + "(" + src_join(n.kids, 1) + ")";
        case Node::Unary: return (n.text == "not" ? "not " : "-") + src_atom(*n.kids[0]);
        case Node::Binary: return src_atom(*n.kids[0]) + " " + n.text + " " + src_atom(*n.kids[1]);
        case Node::Range: return src_atom(*n.kids[0]) + ".." + src_atom(*n.kids[1]);
        case Node::Interp: {
            if (n.kids.empty()) return "\"\"";
            std::string s;
            for (size_t i = 0; i < n.kids.size(); ++i) {
                if (i) s += " + ";
                if (n.kids[i]->kind == Node::String) s += src_quote(n.kids[i]->text);
                else s += src_atom(*n.kids[i]);
            }
            return s;
        }
        default: return "?";
    }
}

// Keep in step with method_spell in selfhost/interp.relic and runtime/c/rl_ops.c.
// A name is listed only when a real built-in or std function takes that value first.
struct Meth { const char* type; const char* name; const char* spell; };
static const Meth kMethods[] = {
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

static const char* method_spell(const std::string& type, const std::string& name) {
    for (const Meth& m : kMethods)
        if (type == m.type && name == m.name) return m.spell;
    return nullptr;
}

static std::string call_inside(const Ast& field, const Ast& call) {
    std::string s = src_expr(*field.kids[0]);
    for (size_t i = 1; i < call.kids.size(); ++i) {
        s += ", ";
        s += src_expr(*call.kids[i]);
    }
    return s;
}

// spell(inside), at most 80 characters. A longer call keeps the first 80 and adds "...".
// The same cut is in selfhost/interp.relic and runtime/c/rl_ops.c.
static std::string cap_call(const char* spell, const std::string& inside) {
    std::string text = std::string(spell) + "(" + inside + ")";
    size_t chars = 0, i = 0;
    while (i < text.size() && chars < 80) {
        i += utf8_char_size(text, i);
        ++chars;
    }
    if (i >= text.size()) return text;
    return text.substr(0, i) + "...";
}

// The full error for a method-style call, or "" when op_field should run.
static std::string method_message(const Value& obj, const Ast& field, const Ast& call) {
    const char* type = nullptr;
    if (obj.is<std::shared_ptr<List>>()) type = "list";
    else if (obj.is<std::string>()) type = "string";
    else if (obj.is<std::shared_ptr<Map>>()) {
        if (obj.as<std::shared_ptr<Map>>()->has(field.text)) return "";
        type = "map";
    } else {
        return "";
    }
    const char* spell = method_spell(type, field.text);
    if (!spell) return "";
    std::string shown = cap_call(spell, call_inside(field, call));
    if (std::string(type) == "map")
        return "map has no key '" + field.text + "' (write " + shown + ")";
    return std::string("cannot read a field of ") + a_type(obj) + " (write " + shown + ")";
}

Value op_method(const Ast& call, const Value& obj) {
    const Ast& field = *call.kids[0];
    std::string msg = method_message(obj, field, call);
    if (!msg.empty()) fail(field, msg);
    return op_field(field, obj);
}

static std::vector<std::string> module_members(const Module& m) {
    if (!m.scope) return m.members;
    std::vector<std::string> names;
    for (const auto& kv : m.scope->vars)
        if (!kv.first.empty() && kv.first[0] != '_') names.push_back(kv.first);
    return names;
}

static void fail_module_missing(const Ast& n, const Module& m) {
    if (!m.ready) fail(n, "module '" + m.name + "' has no '" + n.text + "' (yet)");
    fail(n, "module '" + m.name + "' has no '" + n.text + "'" + op_suggest(n.text, module_members(m)));
}

Value op_field(const Ast& n, const Value& obj) {
            if (obj.is<std::shared_ptr<Module>>()) {
                const Module& m = *obj.as<std::shared_ptr<Module>>();
                if (!n.text.empty() && n.text[0] == '_')
                    fail(n, "'" + n.text + "' is private to module '" + m.name + "'");
                if (m.lookup) {
                    const Value* v = m.lookup(n.text);
                    if (!v) fail_module_missing(n, m);
                    return *v;
                }
                auto it = m.scope->vars.find(n.text);
                if (it == m.scope->vars.end())
                    fail_module_missing(n, m);
                return it->second;
            }
            if (!obj.is<std::shared_ptr<Map>>())
                fail(n, std::string("cannot read a field of ") + a_type(obj));
            const Map& m = *obj.as<std::shared_ptr<Map>>();
            if (!m.has(n.text)) fail(n, "map has no key '" + n.text + "'" + op_suggest(n.text, map_keys(m)));
            return m.items.at(n.text);
}

Value op_index(const Ast& n, const Value& obj, const Value& idx) {
            if (obj.is<std::shared_ptr<List>>()) {
                const List& l = *obj.as<std::shared_ptr<List>>();
                return l[list_slot(*n.kids[1], idx, l.size())];
            }
            if (obj.is<std::string>()) {
                const std::string& s = obj.as<std::string>();
                long long i = whole(*n.kids[1], idx, "string index");
                size_t at = i < 0 ? s.size() : str_offset(obj, static_cast<size_t>(i));
                if (at >= s.size()) list_slot(*n.kids[1], idx, str_len(obj), "string index");  // fails
                return Value(s.substr(at, utf8_char_size(s, at)));
            }
            if (obj.is<std::shared_ptr<Map>>()) {
                if (!idx.is<std::string>()) fail(*n.kids[1], std::string("map keys must be strings, got ") + type_name(idx));
                const Map& m = *obj.as<std::shared_ptr<Map>>();
                const std::string& k = idx.as<std::string>();
                if (!m.has(k)) fail(*n.kids[1], "map has no key '" + k + "'" + op_suggest(k, map_keys(m)));
                return m.items.at(k);
            }
            fail(n, std::string("cannot index ") + a_type(obj));
}

void op_set_field(const Ast& target, const Value& obj, Value v) {
    if (obj.is<std::shared_ptr<Module>>())
        fail(target, "cannot change a module's names from outside; give it a function that does it");
    if (!obj.is<std::shared_ptr<Map>>())
        fail(target, std::string("cannot set a field on ") + a_type(obj));
    obj.as<std::shared_ptr<Map>>()->set(target.text, std::move(v));
}

void op_set_index(const Ast& target, const Value& obj, const Value& idx, Value v) {
    if (obj.is<std::shared_ptr<List>>()) {
        List& l = *obj.as<std::shared_ptr<List>>();
        l[list_slot(*target.kids[1], idx, l.size())] = std::move(v);
    } else if (obj.is<std::shared_ptr<Map>>()) {
        if (!idx.is<std::string>()) fail(*target.kids[1], std::string("map keys must be strings, got ") + type_name(idx));
        obj.as<std::shared_ptr<Map>>()->set(idx.as<std::string>(), std::move(v));
    } else {
        fail(target, std::string("cannot set an index on ") + a_type(obj));
    }
}

[[noreturn]] void fail_at(const Ast& at, const std::string& msg) { fail(at, msg); }

void op_range_start(const Ast& n, const Value& av) { whole(*n.kids[0], av, "range start"); }

void op_range_bounds(const Ast& n, const Value& av, const Value& bv, long long& a, long long& b) {
    a = whole(*n.kids[0], av, "range start");
    b = whole(*n.kids[1], bv, "range end");
    if (b - a > 10000000) fail(n, "range is too large");
}

Value op_range(const Ast& n, const Value& av, const Value& bv) {
    long long a, b;
    op_range_bounds(n, av, bv, a, b);
    auto l = std::make_shared<List>();
    for (long long i = a; i < b; ++i) l->emplace_back(static_cast<long long>(i));
    return Value(l);
}

bool op_condition(const Ast& n, const Value& v, const char* what) {
    if (!v.is<bool>())
        fail(n, std::string(what) + " must be true or false, got " + type_name(v));
    return v.as<bool>();
}

List op_loop_items(const Ast& at, const Value& src) {
    List items;
    if (src.is<std::shared_ptr<List>>()) {
        items = *src.as<std::shared_ptr<List>>();
    } else if (src.is<std::string>()) {
        const std::string& s = src.as<std::string>();
        for (size_t i = 0; i < s.size();) {
            size_t n = utf8_char_size(s, i);
            items.emplace_back(s.substr(i, n));
            i += n;
        }
    } else if (src.is<std::shared_ptr<Map>>()) {
        src.as<std::shared_ptr<Map>>()->each_key([&](const std::string& k) { items.emplace_back(k); });
    } else {
        fail(at, std::string("cannot loop over ") + a_type(src));
    }
    return items;
}

bool op_type_ok(const std::string& t, const Value& v) {
    if (t == "any") return true;
    if (t == "number") return is_num(v);
    return t == type_name(v);
}

void op_check_type(const Ast& at, const std::string& t, const Value& v, const std::string& what) {
    if (!op_type_ok(t, v)) fail(at, what + " " + t + ", got " + type_name(v));
}

const std::string& op_hint(const Ast& n) {
    static const std::string none;
    size_t i = n.kind == Node::Let ? 1 : n.kind == Node::Fun ? 2 : 0;
    if (n.kids.size() > i && n.kids[i]->kind == Node::Type) return n.kids[i]->text;
    return none;
}

std::string op_arity_message(const std::string& name, size_t want, size_t got) {
    return name + "() takes " + std::to_string(want) + " argument" + (want == 1 ? "" : "s") +
           ", got " + std::to_string(got);
}

std::string op_arity_range(const std::string& name, size_t least, size_t most, size_t got) {
    if (least == most) return op_arity_message(name, least, got);
    if (least == 0)
        return name + "() takes at most " + std::to_string(most) + " argument" + (most == 1 ? "" : "s") +
               ", got " + std::to_string(got);
    return name + "() takes " + std::to_string(least) + " to " + std::to_string(most) + " arguments, got " +
           std::to_string(got);
}

Value op_call_builtin(const Ast& n, const Builtin& b, std::vector<Value>& args) {
    if (b.arity >= 0 && static_cast<int>(args.size()) != b.arity)
        fail(n, op_arity_message(b.name, static_cast<size_t>(b.arity), args.size()));
    try {
        return b.fn(args);
    } catch (const std::string& msg) {
        if (b.name == "fail") fail(n, msg);  // fail("msg") raises the message as written
        fail(n, b.name + "(): " + msg);
    }
}

Value op_error_value(const RuntimeError& e) {
    auto m = std::make_shared<Map>();
    m->set("message", Value(e.message()));
    m->set("line", Value(static_cast<long long>(e.line)));
    m->set("col", Value(static_cast<long long>(e.col)));
    return Value(m);
}

Interpreter::Interpreter(std::ostream& out)
    : out_(out), builtins_(std::make_shared<Env>()), globals_(std::make_shared<Env>(builtins_)) {
    install_builtins();
}

void Interpreter::reset_repl() {
    globals_ = std::make_shared<Env>(builtins_);
    modules_.clear();
    module_trees_.clear();
}

namespace fs = std::filesystem;

// Folder that `use` paths in `file` resolve against.
std::string folder_of(const std::string& file) {
    if (file.empty() || file == "<repl>") return "";
    size_t cut = file.find_last_of("/\\");
    return cut == std::string::npos ? "" : file.substr(0, cut + 1);
}

// Where `use std/...` looks: $RELIC_STD if set, else the std/ folder of the
// source tree this host was built from.
std::string std_root() {
    const char* env = std::getenv("RELIC_STD");
    std::string r = env && *env ? env : RELIC_STD_DIR;
    if (!r.empty() && r.back() != '/' && r.back() != '\\') r += '/';
    return r;
}

std::string key_of(const std::string& file) {
    std::error_code ec;
    fs::path k = fs::weakly_canonical(fs::path(file), ec);
    return ec ? file : k.generic_string();
}

std::string module_path(const std::string& importer, const std::string& use_path) {
    return use_path.rfind("std/", 0) == 0 ? std_root() + use_path.substr(4) + ".relic"
                                          : folder_of(importer) + use_path + ".relic";
}

namespace {
bool in_std(const std::string& file) {
    if (file.empty()) return false;
    std::string root = key_of(std_root());
    std::string k = key_of(file);
    return k.size() > root.size() && k.compare(0, root.size(), root) == 0;
}
}  // namespace

std::string op_suggest(const std::string& name, const std::vector<std::string>& candidates) {
    size_t limit = name.size() >= 5 ? 2 : 1;
    std::string best;
    size_t best_d = limit + 1;
    for (const auto& c : candidates) {
        if (c == name || c.empty()) continue;
        if (c.rfind("host_", 0) == 0 && name.rfind("host_", 0) != 0) continue;
        size_t lo = c.size() < name.size() ? name.size() - c.size() : c.size() - name.size();
        if (lo > limit) continue;
        std::vector<size_t> row(c.size() + 1);
        for (size_t j = 0; j <= c.size(); ++j) row[j] = j;
        for (size_t i = 1; i <= name.size(); ++i) {
            size_t diag = row[0];
            row[0] = i;
            for (size_t j = 1; j <= c.size(); ++j) {
                size_t up = row[j];
                row[j] = std::min({row[j] + 1, row[j - 1] + 1, diag + (name[i - 1] == c[j - 1] ? 0 : 1)});
                diag = up;
            }
        }
        size_t d = row[c.size()];
        if (d >= name.size()) continue;
        if (d < best_d || (d == best_d && c < best)) {
            best_d = d;
            best = c;
        }
    }
    return best.empty() ? "" : " (did you mean '" + best + "'?)";
}

void op_std_boundary(RuntimeError& e, const std::string& callee_file, const std::string& caller_file,
                     const std::string& fname, int line, int col) {
    if (!in_std(callee_file) || in_std(caller_file)) return;
    if (!e.file.empty() && !in_std(e.file)) return;  // error was in user code, e.g. a callback
    std::string stem = callee_file.substr(callee_file.find_last_of("/\\") + 1);
    stem = stem.substr(0, stem.rfind('.'));
    std::string msg = e.message();
    std::string head = stem + "." + fname + "(): ";
    if (msg.rfind("host_", 0) == 0 && msg.find("(): ") != std::string::npos)
        msg = head + msg.substr(msg.find("(): ") + 4);
    RuntimeError r(line, col, msg);
    r.file = caller_file;
    e = r;
}

void Interpreter::set_main_file(const std::string& path) {
    current_file_ = path;
    if (path.empty() || path == "<repl>") return;
    // Register the main file, so a module that uses it back gets this same
    // scope instead of running the file a second time.
    std::string name = fs::path(path).stem().string();
    modules_[key_of(path)] = std::make_shared<Module>(Module{name, path, globals_, {}, false, {}});
}

Value Interpreter::load_module(const Ast& use) {
    std::string file = use.text.rfind("std/", 0) == 0 ? std_root() + use.text.substr(4) + ".relic"
                                                      : folder_of(current_file_) + use.text + ".relic";
    std::string key = key_of(file);
    auto it = modules_.find(key);
    if (it != modules_.end()) return Value(it->second);  // loaded, or loading (a cycle)

    std::ifstream in(file, std::ios::binary);
    if (!in) fail(use, "cannot find module '" + use.text + "' (no file " + use.text + ".relic)");
    std::stringstream ss;
    ss << in.rdbuf();

    std::string name = use.text.substr(use.text.find_last_of('/') + 1);
    auto mod = std::make_shared<Module>(Module{name, file, std::make_shared<Env>(builtins_), {}, false, {}});
    modules_[key] = mod;  // before running, so cycles find it

    std::string saved = current_file_;
    current_file_ = file;
    struct Restore { std::string& cur; std::string old; ~Restore() { cur = old; } } restore{current_file_, saved};
    try {
        module_trees_.push_back(parse(lex(ss.str())));
    } catch (const LexError& e) {
        RuntimeError r(e.line, e.col, e.what());
        r.file = file;
        r.end_col = e.end_col;
        r.hint = e.hint;
        throw r;
    } catch (const ParseError& e) {
        RuntimeError r(e.line, e.col, e.what());
        r.file = file;
        r.end_col = e.end_col;
        r.hint = e.hint;
        throw r;
    }
    const Ast& prog = *module_trees_.back();
    try {
        for (const auto& st : prog.kids) {
            Flow f = exec(*st, mod->scope);
            if (f == Flow::Return) fail(*flow_node_, "'return' outside a function");
            if (f == Flow::Break) fail(*flow_node_, "'break' outside a loop");
            if (f == Flow::Next) fail(*flow_node_, "'next' outside a loop");
        }
    } catch (RuntimeError& e) {
        if (e.file.empty()) e.file = file;
        throw;
    }
    mod->ready = true;
    return Value(mod);
}

void Interpreter::run(const Ast& program, Value* last) {
    if (!stack_base_) {
        char here = 0;
        stack_base_ = &here;
        // Leave a quarter of the stack (at least 256 KB) for built-ins, the GC
        // and the error path below the last guarded frame.
        std::size_t size = native_stack_size();
        std::size_t spare = size / 4 > (std::size_t(256) << 10) ? size / 4 : (std::size_t(256) << 10);
        stack_budget_ = size > spare ? size - spare : size / 2;
    }
    for (size_t i = 0; i < program.kids.size(); ++i) {
        const Ast& s = *program.kids[i];
        if (last && i + 1 == program.kids.size() && s.kind == Node::ExprStmt) {
            *last = eval(*s.kids[0], globals_);
            return;
        }
        Flow f = exec(s, globals_);
        if (f == Flow::Return) fail(*flow_node_, "'return' outside a function");
        if (f == Flow::Break) fail(*flow_node_, "'break' outside a loop");
        if (f == Flow::Next) fail(*flow_node_, "'next' outside a loop");
    }
}

Interpreter::Flow Interpreter::exec_block(const Ast& block, std::shared_ptr<Env> env) {
    for (const auto& s : block.kids) {
        Flow f = exec(*s, env);
        if (f != Flow::Normal) return f;
    }
    return Flow::Normal;
}

bool Interpreter::condition(const Ast& n, const std::shared_ptr<Env>& env, const char* what) {
    Value v = eval(n, env);
    if (!v.is<bool>())
        fail(n, std::string(what) + " must be true or false, got " + type_name(v));
    return v.as<bool>();
}

Interpreter::Flow Interpreter::exec(const Ast& n, const std::shared_ptr<Env>& env) {
    switch (n.kind) {
        case Node::Let: {
            Value v = eval(*n.kids[0], env);
            const std::string& hint = op_hint(n);
            if (!hint.empty()) {
                op_check_type(*n.kids[0], hint, v, "'" + n.text + "' must be");
                env->hints[n.text] = hint;
            } else if (!env->hints.empty()) {
                env->hints.erase(n.text);
            }
            env->vars[n.text] = std::move(v);
            return Flow::Normal;
        }
        case Node::Assign: {
            const Ast& t = *n.kids[0];
            const Ast& r = *n.kids[1];
            if (t.kind == Node::Name && r.kind == Node::Binary && r.kids.size() == 2 && r.kids[0]->kind == Node::Name &&
                r.kids[1]->kind != Node::Number && r.text == "+" && r.kids[0]->text == t.text)
                assign(t, add_to(t, r, env), env, r);
            else
                assign(t, eval(r, env), env, r);
            return Flow::Normal;
        }
        case Node::ExprStmt:
            eval(*n.kids[0], env);
            return Flow::Normal;
        case Node::Fun: {
            auto f = std::make_shared<Function>(n.text, &n, env, nullptr, nullptr, std::string());
            f->file = current_file_;
            env->vars[n.text] = Value(f);
            return Flow::Normal;
        }
        case Node::If:
            if (condition(*n.kids[0], env, "'if' condition"))
                return exec_block(*n.kids[1], std::make_shared<Env>(env));
            if (n.kids.size() > 2) {
                const Ast& alt = *n.kids[2];
                if (alt.kind == Node::If) return exec(alt, env);
                return exec_block(alt, std::make_shared<Env>(env));
            }
            return Flow::Normal;
        case Node::While:
            while (condition(*n.kids[0], env, "'while' condition")) {
                gc_maybe();
                Flow f = exec_block(*n.kids[1], std::make_shared<Env>(env));
                if (f == Flow::Break) break;
                if (f == Flow::Return) return f;
            }
            return Flow::Normal;
        case Node::For: {
            Value src = eval(*n.kids[0], env);
            List items = op_loop_items(*n.kids[0], src);  // a copy: changes in the loop do not affect it
            for (auto& item : items) {
                gc_maybe();
                auto scope = std::make_shared<Env>(env);
                scope->vars[n.text] = item;
                Flow f = exec_block(*n.kids[1], scope);
                if (f == Flow::Break) break;
                if (f == Flow::Return) return f;
            }
            return Flow::Normal;
        }
        case Node::Return:
            ret_ = n.kids.empty() ? Value() : eval(*n.kids[0], env);
            flow_node_ = &n;
            return Flow::Return;
        case Node::Use: {
            Value m = load_module(n);
            env->vars[n.kids.empty() ? m.as<std::shared_ptr<Module>>()->name : n.kids[0]->text] = m;
            return Flow::Normal;
        }
        case Node::Try: {
            int saved_depth = depth_;
            Value err;
            try {
                return exec_block(*n.kids[0], std::make_shared<Env>(env));
            } catch (RuntimeError& e) {
                err = op_error_value(e);
            }
            // The catch block runs here, after the throw is done with: MSVC runs a
            // C++ catch clause on top of the frames that threw, so running it in
            // there would start it as deep as the error was (see check_stack).
            depth_ = saved_depth;
            auto scope = std::make_shared<Env>(env);
            if (!n.text.empty()) scope->vars[n.text] = err;
            return exec_block(*n.kids[1], scope);
        }
        case Node::Break:
            flow_node_ = &n;
            return Flow::Break;
        case Node::Next:
            flow_node_ = &n;
            return Flow::Next;
        default:
            fail(n, std::string("cannot run a ") + node_name(n.kind) + " here");
    }
}

void Interpreter::assign(const Ast& target, Value v, const std::shared_ptr<Env>& env, const Ast& value_at) {
    if (target.kind == Node::Name) {
        Env* e = env->find_env(target.text);
        // Built-ins are not declared names: `print = 1` is an error, as on the VM.
        if (!e || e == builtins_.get()) fail(target, "'" + target.text + "' is not declared; use 'let " + target.text + " = ...'");
        if (!e->hints.empty()) {
            auto h = e->hints.find(target.text);
            if (h != e->hints.end()) op_check_type(value_at, h->second, v, "'" + target.text + "' must be");
        }
        e->vars[target.text] = std::move(v);
        return;
    }
    Value obj = eval(*target.kids[0], env);
    if (target.kind == Node::Field) return op_set_field(target, obj, std::move(v));
    Value idx = eval(*target.kids[1], env);
    op_set_index(target, obj, idx, std::move(v));
}

// The value of x + e in `x = x + e`: strings are added in place when only x
// holds x's buffer (str_append_in_place), as on the VM. Out of exec, so its
// frame stays small.
RELIC_TREE_NOINLINE Value Interpreter::add_to(const Ast& t, const Ast& r, const std::shared_ptr<Env>& env) {
    if (stack_base_) check_stack(r);
    Value a = eval(*r.kids[0], env);
    Value b = eval(*r.kids[1], env);
    Value* slot = std::holds_alternative<Str>(b.v) ? env->find(t.text) : nullptr;
    if (slot && str_append_in_place(*slot, a, b)) return a;
    return op_binary(r, a, b);
}

void Interpreter::check_stack(const Ast& at) {
    char here = 0;
    const char* p = &here;
    std::size_t used = p < stack_base_ ? static_cast<std::size_t>(stack_base_ - p) : static_cast<std::size_t>(p - stack_base_);
    if (used > stack_budget_)
        fail(at, "too much recursion (calls and expressions nest too deeply for the stack)");
}

Value Interpreter::eval(const Ast& n, const std::shared_ptr<Env>& env) {
    if (stack_base_) check_stack(n);
    switch (n.kind) {
        case Node::Number: return op_number(n);
        case Node::String: return Value(n.text);
        case Node::True: return Value(true);
        case Node::False: return Value(false);
        case Node::None: return Value();
        case Node::Name: {
            Value* v = env->find(n.text);
            if (!v) {
                std::vector<std::string> names;
                for (Env* e = env.get(); e; e = e->parent.get())
                    for (const auto& kv : e->vars) names.push_back(kv.first);
                std::string sug = op_suggest(n.text, names);
                if (sug.empty())
                    if (const char* note = diag::name_mistake(n.text)) sug = std::string(" (") + note + ")";
                fail(n, "'" + n.text + "' is not defined" + sug);
            }
            return *v;
        }
        case Node::Interp: {
            std::string s;
            for (const auto& part : n.kids) s += show(eval(*part, env));
            return Value(s);
        }
        case Node::List: {
            auto l = std::make_shared<List>();
            for (const auto& k : n.kids) l->push_back(eval(*k, env));
            return Value(l);
        }
        case Node::Map: {
            auto m = std::make_shared<Map>();
            for (const auto& p : n.kids) m->set(p->text, eval(*p->kids[0], env));
            return Value(m);
        }
        case Node::Range: {
            long long a = whole(*n.kids[0], eval(*n.kids[0], env), "range start");
            long long b = whole(*n.kids[1], eval(*n.kids[1], env), "range end");
            if (b - a > 10000000) fail(n, "range is too large");
            auto l = std::make_shared<List>();
            for (long long i = a; i < b; ++i) l->emplace_back(static_cast<long long>(i));
            return Value(l);
        }
        case Node::Unary: return op_unary(n, eval(*n.kids[0], env));
        case Node::Binary: return binary(n, env);
        case Node::Call: return call(n, env);
        case Node::Field: return op_field(n, eval(*n.kids[0], env));
        case Node::Index: {
            Value obj = eval(*n.kids[0], env);
            Value idx = eval(*n.kids[1], env);
            return op_index(n, obj, idx);
        }
        default:
            fail(n, std::string("cannot evaluate a ") + node_name(n.kind));
    }
}

Value Interpreter::binary(const Ast& n, const std::shared_ptr<Env>& env) {
    const std::string& op = n.text;
    if (op == "and" || op == "or") {
        bool left = condition(*n.kids[0], env, ("'" + op + "' operand").c_str());
        if (op == "and" && !left) return Value(false);
        if (op == "or" && left) return Value(true);
        return Value(condition(*n.kids[1], env, ("'" + op + "' operand").c_str()));
    }
    Value a = eval(*n.kids[0], env);
    Value b = eval(*n.kids[1], env);
    return op_binary(n, a, b);
}

Value Interpreter::call(const Ast& n, const std::shared_ptr<Env>& env) {
    const Ast& callee_n = *n.kids[0];
    Value callee = callee_n.kind == Node::Field ? op_method(n, eval(*callee_n.kids[0], env)) : eval(callee_n, env);
    std::vector<Value> args;
    for (size_t i = 1; i < n.kids.size(); ++i) args.push_back(eval(*n.kids[i], env));

    if (callee.is<std::shared_ptr<Builtin>>())
        return op_call_builtin(n, *callee.as<std::shared_ptr<Builtin>>(), args);
    if (!callee.is<std::shared_ptr<Function>>())
        fail(n, std::string("cannot call ") + a_type(callee));

    const Function& f = *callee.as<std::shared_ptr<Function>>();
    const Ast& params = *f.node->kids[0];
    size_t nreq = 0;
    for (const auto& prm : params.kids) {
        if (param_default(*prm)) break;
        ++nreq;
    }
    if (args.size() < nreq || args.size() > params.kids.size())
        fail(n, op_arity_range(f.name, nreq, params.kids.size(), args.size()));
    for (size_t i = 0; i < args.size(); ++i) {
        const Ast& prm = *params.kids[i];
        if (const Ast* hint = param_type(prm))
            op_check_type(n, hint->text, args[i], f.name + "() argument '" + prm.text + "' must be");
    }
    gc_maybe();
    if (depth_ >= kMaxDepth) fail(n, "too much recursion (more than " + std::to_string(kMaxDepth) + " calls deep)");

    auto scope = std::make_shared<Env>(f.closure);
    for (size_t i = 0; i < args.size(); ++i) {
        const Ast& prm = *params.kids[i];
        if (const Ast* hint = param_type(prm)) scope->hints[prm.text] = hint->text;
        scope->vars[prm.text] = args[i];
    }
    const std::string& ret_hint = op_hint(*f.node);
    const std::string ret_what = f.name + "() must return";

    const Ast& body = *f.node->kids[1];
    ++depth_;
    struct Guard { int& d; ~Guard() { --d; } } guard{depth_};
    std::string saved = current_file_;
    current_file_ = f.file;  // so a `use` or `fun` inside resolves against the right file
    struct Restore { std::string& cur; std::string old; ~Restore() { cur = old; } } restore{current_file_, saved};
    Flow fl;
    try {
        // A missing argument's default runs here, in this call, seeing the
        // arguments already bound. The next call evaluates it again.
        for (size_t i = args.size(); i < params.kids.size(); ++i) {
            const Ast& prm = *params.kids[i];
            const Ast* def = param_default(prm);
            Value v = eval(*def, scope);
            if (const Ast* hint = param_type(prm)) {
                op_check_type(*def, hint->text, v, f.name + "() argument '" + prm.text + "' must be");
                scope->hints[prm.text] = hint->text;
            }
            scope->vars[prm.text] = std::move(v);
        }
        if (body.kind != Node::Block) {  // short form: fun f(x) = expr
            Value r = eval(body, scope);
            if (!ret_hint.empty()) op_check_type(body, ret_hint, r, ret_what);
            return r;
        }
        fl = exec_block(body, scope);
        if (fl == Flow::Break) fail(*flow_node_, "'break' outside a loop");
        if (fl == Flow::Next) fail(*flow_node_, "'next' outside a loop");
        if (fl == Flow::Return) {
            Value r = std::move(ret_);
            ret_ = Value();
            if (!ret_hint.empty()) op_check_type(*flow_node_, ret_hint, r, ret_what);
            return r;
        }
        if (!ret_hint.empty()) op_check_type(*f.node, ret_hint, Value(), ret_what);
    } catch (RuntimeError& e) {
        if (e.file.empty() && f.file != saved) e.file = f.file;
        op_std_boundary(e, f.file, saved, f.name, n.line, n.col);
        throw;
    }
    return Value();
}

}  // namespace relic
