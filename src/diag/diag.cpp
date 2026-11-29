#include "diag/diag.hpp"

#include "lexer/token.hpp"

#include <fstream>

namespace relic::diag {

namespace {

size_t utf8_length_at(const std::string& text, size_t at) {
    unsigned char lead = static_cast<unsigned char>(text[at]);
    // Match the lexer and string iterator, including structurally shaped
    // sequences whose scalar value is invalid.
    size_t length = lead < 0x80 ? 1 : (lead >> 5) == 6 ? 2
                  : (lead >> 4) == 14 ? 3 : (lead >> 3) == 30 ? 4 : 1;
    if (length == 1 || at + length > text.size()) return 1;
    for (size_t i = 1; i < length; ++i)
        if ((static_cast<unsigned char>(text[at + i]) & 0xC0) != 0x80) return 1;
    return length;
}

bool valid_utf8_continuation(const std::string& text, size_t at) {
    size_t first = at > 3 ? at - 3 : 0;
    for (size_t start = first; start < at; ++start) {
        size_t length = utf8_length_at(text, start);
        if (length > 1 && at < start + length) return true;
    }
    return false;
}

} // namespace

// The source line an error points at, with carets under the columns:
//     print(cuont)
//           ^
// end_col draws through that column (one caret when it is col).
// Empty when the line is blank or not there.
std::string snippet_line(std::string text, int col, int end_col) {
    if (col < 1) return "";
    if (end_col < col) end_col = col;
    if (!text.empty() && text.back() == '\r') text.pop_back();
    if (text.find_first_not_of(" \t") == std::string::npos) return "";
    // Very long lines are cut to a window around the column. Columns count
    // characters, so the window start is found by walking that many
    // characters in, and the column is moved by the characters cut off.
    // The window itself stays 160 bytes, stepped to character edges.
    if (text.size() > 160) {
        size_t skip = static_cast<size_t>(col) > 80 ? static_cast<size_t>(col) - 80 : 0;
        size_t from = 0;
        size_t cut = 0;
        while (from < text.size() && cut < skip) {
            from += utf8_length_at(text, from);
            ++cut;
        }
        size_t to = from + 160;
        while (to < text.size() && valid_utf8_continuation(text, to)) ++to;
        text = text.substr(from, to - from);
        col -= static_cast<int>(cut);
        end_col -= static_cast<int>(cut);
        if (end_col < col) end_col = col;
    }
    std::string pad;
    // Columns count characters: one pad space per character before the column.
    for (size_t i = 0, n = 0; n + 1 < static_cast<size_t>(col) && i < text.size(); ++n) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        pad += c == '\t' ? '\t' : ' ';
        i += utf8_length_at(text, i);
    }
    int marks = end_col - col + 1;
    if (marks < 1) marks = 1;
    if (marks > 200) marks = 200;
    return "    " + text + "\n    " + pad + std::string(static_cast<size_t>(marks), '^') + "\n";
}

// Empty when the file cannot be read or the line is not there.
std::string snippet(const std::string& path, int line, int col, int end_col = 0) {
    if (line < 1 || col < 1) return "";
    std::ifstream f(path, std::ios::binary);
    if (!f) return "";
    std::string text;
    for (int i = 0; i < line; ++i)
        if (!std::getline(f, text)) return "";
    return snippet_line(text, col, end_col);
}

// Line `line` of text (1-based), without its newline. Empty when that line was not started.
std::string line_of(const std::string& text, int line) {
    if (line < 1) return "";
    int n = 1;
    size_t i = 0;
    while (n < line && i < text.size()) {
        if (text[i] == '\n') ++n;
        ++i;
    }
    if (n != line || i == text.size()) return "";
    size_t end = text.find('\n', i);
    if (end == std::string::npos) end = text.size();
    return text.substr(i, end - i);
}

std::string format(const std::string& path, int line, int col, const std::string& msg, const Note& note,
                   const char* kind) {
    std::string out = path + ":" + std::to_string(line) + ":" + std::to_string(col) + ": " + kind + ": " + msg +
                      "\n" + snippet(path, line, col, note.end_col);
    if (!note.hint.empty()) out += "hint: " + note.hint + "\n";
    return out;
}

std::string format(const std::string& path, int line, int col, const std::string& msg, const char* kind) {
    return format(path, line, col, msg, Note{}, kind);
}

std::string format_text(const std::string& path, const std::string& text, int line, int col, const std::string& msg,
                        const Note& note, const char* kind) {
    std::string out = path + ":" + std::to_string(line) + ":" + std::to_string(col) + ": " + kind + ": " + msg +
                      "\n" + snippet_line(line_of(text, line), col, note.end_col);
    if (!note.hint.empty()) out += "hint: " + note.hint + "\n";
    return out;
}

namespace {

struct LexRow {
    const char* g;
    char next;
    const char* msg;
    const char* hint;
    int extra;
};
const LexRow kLex[] = {
    {"&", '&', "unexpected '&&'", "Relic uses 'and', not '&&'", 1},
    {"$", '\0', "unexpected character '$'", "Relic names have no '$' in front", 0},
    {"&", '\0', "unexpected character '&'", "Relic uses 'and', not '&'", 0},
    {"|", '|', "unexpected '||'", "Relic uses 'or', not '||'", 1},
    {"|", '\0', "unexpected character '|'", "Relic uses 'or', not '|'", 0},
    {";", '\0', "unexpected character ';'", "statements end at a newline; delete the semicolon", 0},
    {"'", '\0', "single quotes are not strings", "strings use straight double quotes", 0},
    {"`", '\0', "backticks are not strings", "strings use straight double quotes, not backticks", 0},
    {"~", '\0', "unexpected character '~'", "write 'not' to negate a boolean", 0},
    {"?", '\0', "unexpected character '?'", "Relic has no ternary operator; use if and else", 0},
    {"@", '\0', "unexpected character '@'", "Relic does not use '@'", 0},
    {"^", '\0', "unexpected character '^'", "Relic has no xor operator", 0},
    {"\x5c", '\0', "a backslash is not an operator", "escapes belong inside a string", 0},
    {"\xe2\x80\x93", '\0', "unexpected character '\xe2\x80\x93'", "this dash is not a minus sign; use '-'", 0},
    {"\xe2\x80\x94", '\0', "unexpected character '\xe2\x80\x94'", "this dash is not a minus sign; use '-'", 0},
    {"\xe2\x88\x92", '\0', "unexpected character '\xe2\x88\x92'", "this minus sign is not '-'; use '-'", 0},
    {"\xc3\x97", '\0', "unexpected character '\xc3\x97'", "multiplication is '*'", 0},
    {"\xc3\xb7", '\0', "unexpected character '\xc3\xb7'", "division is '/'", 0},
    {"\xe2\x89\xa0", '\0', "unexpected character '\xe2\x89\xa0'", "write '!=' to test inequality", 0},
    {"\xe2\x89\xa4", '\0', "unexpected character '\xe2\x89\xa4'", "write '<='", 0},
    {"\xe2\x89\xa5", '\0', "unexpected character '\xe2\x89\xa5'", "write '>='", 0},
    {"\xe2\x80\xa6", '\0', "unexpected character '\xe2\x80\xa6'", "a range is written '..'", 0},
    {"\xe2\x86\x92", '\0', "unexpected character '\xe2\x86\x92'", "Relic has no arrow character", 0},
    {"\xc2\xac", '\0', "unexpected character '\xc2\xac'", "write 'not'", 0},
    {"\xe2\x88\xa7", '\0', "unexpected character '\xe2\x88\xa7'", "write 'and'", 0},
    {"\xe2\x88\xa8", '\0', "unexpected character '\xe2\x88\xa8'", "write 'or'", 0},
    {nullptr, 0, nullptr, nullptr, 0},
};

struct ExpectRow {
    const char* what;
    int got;
    const char* got_text;
    int prev;
    const char* prev_text;
    const char* msg;
    const char* hint;
    int cover_prev;
    int cover_got;
};
const ExpectRow kExpect[] = {
    {"an expression", (int)relic::Tok::Assign, "", (int)relic::Tok::Plus, "", "Relic has no '+='", "write it out, as in x = x + n", 1, 1},
    {"an expression", (int)relic::Tok::Assign, "", (int)relic::Tok::Minus, "", "Relic has no '-='", "write it out, as in x = x - n", 1, 1},
    {"an expression", (int)relic::Tok::Assign, "", (int)relic::Tok::Star, "", "Relic has no '*='", "write it out, as in x = x * n", 1, 1},
    {"an expression", (int)relic::Tok::Assign, "", (int)relic::Tok::Slash, "", "Relic has no '/='", "write it out, as in x = x / n", 1, 1},
    {"an expression", (int)relic::Tok::Assign, "", (int)relic::Tok::Percent, "", "Relic has no '%='", "write it out, as in x = x % n", 1, 1},
    {"an expression", (int)relic::Tok::Assign, "", (int)relic::Tok::EqEq, "", "Relic has no '==='", "compare with '=='; '=' assigns", 1, 1},
    {"an expression", (int)relic::Tok::Assign, "", (int)relic::Tok::BangEq, "", "Relic has no '!=='", "compare with '!='", 1, 1},
    {"an expression", (int)relic::Tok::Greater, "", (int)relic::Tok::Minus, "", "Relic has no '->'", "there is no arrow; write the steps out", 1, 1},
    {"an expression", (int)relic::Tok::Greater, "", (int)relic::Tok::Assign, "", "Relic has no '=>'", "a function is written 'fun name() = ...'", 1, 1},
    {"end of line", (int)relic::Tok::Colon, "", -1, "", "", "Relic statements do not end with a colon", 0, 1},
    {"an expression", (int)relic::Tok::Slash, "", (int)relic::Tok::Slash, "", "comments start with '#'", "a comment runs from '#' to the end of the line", 1, 1},
    {"an expression", (int)relic::Tok::Star, "", (int)relic::Tok::Slash, "", "Relic comments start with '#', not '/*'", "delete the '/*'", 1, 1},
    {"an expression", (int)relic::Tok::Greater, "", (int)relic::Tok::Greater, "", "Relic has no '>>'", "Relic has no bit shift; write the number you mean", 1, 1},
    {"an expression", (int)relic::Tok::Less, "", (int)relic::Tok::Less, "", "Relic has no '<<'", "Relic has no bit shift; write the number you mean", 1, 1},
    {"an expression", (int)relic::Tok::Star, "", (int)relic::Tok::Star, "", "Relic has no '**'", "write it out, as in x * x", 1, 1},
    {"an expression", (int)relic::Tok::Plus, "", (int)relic::Tok::Plus, "", "Relic has no '++'", "write the new value out, as in n = n + 1", 1, 1},
    {"end of line before the block", (int)relic::Tok::Colon, "", -1, "", "", "Relic headers do not end with a colon; indent the next line 4 spaces", 0, 1},
    {"end of line before the block", (int)relic::Tok::Assign, "", -1, "", "", "compare with '=='; a single '=' assigns", 0, 1},
    {"'=' after the name", (int)relic::Tok::Colon, "", -1, "", "", "use '=', not ':='", 0, 1},
    {"'in' after the loop name", (int)relic::Tok::Name, "of", -1, "", "", "loops are written 'for name in list'", 0, 1},
    {"'in' after the loop name", (int)relic::Tok::Colon, "", -1, "", "", "loops are written 'for name in list', not a colon", 0, 1},
    {"end of line", (int)relic::Tok::Not, "", -1, "", "", "write 'a not in b', or 'not (a in b)' to negate a test", 0, 1},
    {"'catch' after the 'try' block", -1, "", -1, "", "", "a try needs a catch after its block", 0, 1},
    {nullptr, 0, nullptr, 0, nullptr, nullptr, nullptr, 0, 0},
};

struct Pair {
    const char* bad;
    const char* note;
};
const Pair kWords[] = {
    {"func", "functions are written with 'fun', not 'func'"},
    {"function", "functions are written with 'fun', not 'function'"},
    {"def", "functions are written with 'fun', not 'def'"},
    {"fn", "functions are written with 'fun', not 'fn'"},
    {"elseif", "write 'else if', not 'elseif'"},
    {"elif", "write 'else if', not 'elif'"},
    {"elsif", "write 'else if', not 'elsif'"},
    {"var", "bindings start with 'let', not 'var'"},
    {"const", "bindings start with 'let'; Relic has no const"},
    {"int", "write 'let name as int = ...', not a C declaration"},
    {"string", "write 'let name as string = ...'"},
    {"bool", "write 'let name as bool = ...'"},
    {"float", "write 'let name as float = ...'"},
    {"import", "modules are loaded with 'use', not 'import'"},
    {"package", "Relic has no packages; load a file with 'use'"},
    {"print", "call it as print(...); the parentheses are required"},
    {"len", "call it as len(...); the parentheses are required"},
    {"class", "Relic has no classes; use a map or a module"},
    {"switch", "branch with if and else if"},
    {"lambda", "write 'fun name() = ...'"},
    {"except", "catch an error with try and catch"},
    {"struct", "Relic has no structs; use a map"},
    {"enum", "Relic has no enums; use strings, or a map of names"},
    {"interface", "Relic has no interfaces; use a map or a module"},
    {"from", "modules are loaded with 'use', not 'from'"},
    {"local", "bindings start with 'let', not 'local'"},
    {"auto", "bindings start with 'let', not 'auto'"},
    {"until", "loop with 'while not (...)'; Relic has no until"},
    {"unless", "branch with 'if not (...)'; Relic has no unless"},
    {"echo", "call it as print(...); Relic has no echo"},
    {"puts", "call it as print(...); Relic has no puts"},
    {nullptr, nullptr},
};
const Pair kTypes[] = {
    {"integer", "did you mean 'int'?"},
    {"uint", "did you mean 'int'?"},
    {"str", "did you mean 'string'?"},
    {"boolean", "did you mean 'bool'?"},
    {"dict", "did you mean 'map'?"},
    {"array", "did you mean 'list'?"},
    {"void", "did you mean 'none'?"},
    {"nil", "did you mean 'none'?"},
    {"double", "did you mean 'float'?"},
    {"i64", "did you mean 'int'?"},
    {"text", "did you mean 'string'?"},
    {nullptr, nullptr},
};
const Pair kNames[] = {
    {"null", "none is the empty value, not 'null'"},
    {"None", "the empty value is written 'none'"},
    {"undefined", "an unset value is 'none'"},
    {"True", "the boolean is written 'true'"},
    {"False", "the boolean is written 'false'"},
    {"length", "the length of a value is len(value)"},
    {"echo", "printing is print(...)"},
    {"continue", "the loop keyword is 'next', not 'continue'"},
    {"foreach", "loops are written 'for name in list'"},
    {"nil", "the empty value is 'none', not 'nil'"},
    {"finally", "Relic has no finally; put that code after try and catch"},
    {"Infinity", "an infinite float is float('inf')"},
    {"nan", "a non-number is float('nan')"},
    {"NaN", "a non-number is float('nan')"},
    {"PI", "pi is math.pi, from std/math"},
    {"pi", "pi is math.pi, from std/math"},
    {"open", "read or write a file with std/files"},
    {"prompt", "read a line with os.prompt, from std/os"},
    {"math", "math functions are in std/math"},
    {"json", "parse and write text with std/json"},
    {"sort", "sort a list with lists.sort, from std/lists"},
    {"reduce", "reduce is lists.reduce, from std/lists"},
    {"filter", "filter is lists.filter, from std/lists"},
    {"pass", "Relic has no pass; leave the block empty"},
    {"include", "modules are loaded with 'use', not 'include'"},
    {"require", "modules are loaded with 'use', not 'require'"},
    {"lambda", "a function is written 'fun name() = ...'"},
    {"throw", "raise an error with fail(message)"},
    {"raise", "raise an error with fail(message)"},
    {"quit", "leave with os.exit(code), from std/os"},
    {"exit", "leave with os.exit(code), from std/os"},
    {"push", "add an item with append(list, item)"},
    {"cls", "Relic has no cls; pass the value as a parameter"},
    {"super", "Relic has no super; pass the outer value as a parameter"},
    {"this", "Relic has no this; pass the value as a parameter"},
    {"self", "Relic has no self; pass the value as a parameter"},
    {"sizeof", "the length of a value is len(value)"},
    {"size", "the length of a value is len(value)"},
    {"console", "printing is print(...)"},
    {"cout", "printing is print(...)"},
    {"puts", "printing is print(...)"},
    {"Nil", "the empty value is 'none', not 'Nil'"},
    {"nullptr", "the empty value is 'none', not 'nullptr'"},
    {"Null", "the empty value is 'none', not 'Null'"},
    {"NULL", "the empty value is 'none', not 'NULL'"},
    {"sqrt", "sqrt is math.sqrt, from std/math"},
    {"abs", "abs is math.abs, from std/math"},
    {"round", "round is math.round, from std/math"},
    {"upper", "upper is strings.upper, from std/strings"},
    {"lower", "lower is strings.lower, from std/strings"},
    {"split", "split is strings.split, from std/strings"},
    {"join", "join is strings.join, from std/strings"},
    {"map", "map is lists.map, from std/lists"},
    {"zip", "zip is lists.zip, from std/lists"},
    {"range", "a range is written a..b, as in for i in 0..n"},
    {"Math", "math functions are in std/math"},
    {"JSON", "parse and write text with std/json"},
    {"parseInt", "turn text into a number with num(text)"},
    {"toString", "turn a value into text with str(value)"},
    {"String", "turn a value into text with str(value)"},
    {"isinstance", "the type of a value is type(value)"},
    {"min", "min is math.min for two numbers, or lists.min for a list"},
    {"max", "max is math.max for two numbers, or lists.max for a list"},
    {"end", "blocks end where the indentation does; delete 'end'"},
    {"sorted", "sorted is lists.sort, from std/lists, which gives a new list"},
    {"reversed", "reversed is lists.reverse for a list, or strings.reverse for text"},
    {"enumerate", "enumerate is lists.enumerate, from std/lists"},
    {"ceil", "ceil is math.ceil, from std/math"},
    {"trim", "trim is strings.trim, from std/strings"},
    {"replace", "replace is strings.replace, from std/strings"},
    {"contains", "test for an item or a part of text with 'x in value'"},
    {"includes", "test for an item or a part of text with 'x in value'"},
    {"indexOf", "indexOf is lists.index_of for a list, or strings.find for text"},
    {"startsWith", "startsWith is strings.starts_with, from std/strings"},
    {"endsWith", "endsWith is strings.ends_with, from std/strings"},
    {"toUpperCase", "toUpperCase is strings.upper, from std/strings"},
    {"toLowerCase", "toLowerCase is strings.lower, from std/strings"},
    {"parseFloat", "turn text into a number with num(text) or float(text)"},
    {"Object", "a map is written with braces around key: value pairs"},
    {"Array", "a list is written with square brackets around the items"},
    {"dict", "a map is written with braces around key: value pairs"},
    {"random", "random numbers are in std/random; add 'use std/random' first"},
    {"strings", "text helpers are in std/strings; add 'use std/strings' first"},
    {"lists", "list helpers are in std/lists; add 'use std/lists' first"},
    {"time", "clocks and dates are in std/time; add 'use std/time' first"},
    {"substring", "part of a text is slice(text, start, end)"},
    {"forEach", "loops are written 'for name in list'"},
    {"values", "values is maps.values, from std/maps"},
    {"items", "items is maps.items, from std/maps"},
    {"unshift", "put an item at the front with insert(list, 0, item)"},
    {"isdigit", "isdigit is strings.is_digits, from std/strings"},
    {"hasOwnProperty", "test for a key with 'key in map'"},
    {"shift", "take the first item with remove(list, 0)"},
        {"eval", "Relic has no eval"},
        {"set", "Relic has no set type; use a list, or a map of keys"},
        {"sleep", "sleep is time.sleep, from std/time"},
        {"getenv", "environment variables are os.env, from std/os"},
        {"isNaN", "isNaN is math.is_nan, from std/math"},
        {"unwrap", "unwrap is result.unwrap, from std/result"},
        {"flatten", "flatten is lists.flatten, from std/lists"},
        {"median", "median is lists.median, from std/lists"},
        {"padStart", "padStart is strings.pad_left, from std/strings"},
        {"startswith", "startswith is strings.starts_with, from std/strings"},
        {"basename", "basename is paths.base, from std/paths"},
        {"loads", "parse JSON with json.decode, from std/json"},
        {"dumps", "write JSON with json.encode, from std/json"},
        {"read_file", "read a file with files.read, from std/files"},
        {"listdir", "list a folder with files.list, from std/files"},
        {"mkdir", "mkdir is files.make_dir, from std/files"},
        {"getcwd", "getcwd is os.cwd, from std/os"},
        {"files", "file helpers are in std/files; add 'use std/files' first"},
        {"maps", "map helpers are in std/maps; add 'use std/maps' first"},
        {"paths", "path helpers are in std/paths; add 'use std/paths' first"},
        {"graphics", "drawing helpers are in std/graphics; add 'use std/graphics' first"},
        {"result", "ok and err helpers are in std/result; add 'use std/result' first"},
        {"vfs", "a virtual file tree is in std/vfs; add 'use std/vfs' first"},
        {"hasattr", "test for a key with 'key in map'"},
        {"panic", "raise an error with fail(message)"},
        {"isFinite", "isFinite is math.is_finite, from std/math"},
        {"raw_input", "read a line with os.prompt, from std/os"},
        {"capitalize", "capitalize is strings.capitalize, from std/strings"},
        {"factorial", "factorial is math.factorial, from std/math"},
        {"product", "product is lists.product, from std/lists"},
        {"unique", "unique is lists.unique, from std/lists"},
        {"concat", "concat is lists.concat, from std/lists"},
        {"encode", "encode is json.encode, from std/json"},
        {"decode", "decode is json.decode, from std/json"},
        {"now", "now is time.now, from std/time"},
        {"clock", "clock is time.clock, from std/time"},
        {"os", "process and environment helpers are in std/os; add 'use std/os' first"},
        {"csv", "CSV helpers are in std/csv; add 'use std/csv' first"},
        {"io", "file copy and line helpers are in std/io; add 'use std/io' first"},
        {"all", "all is lists.all, from std/lists"},
        {"any", "any is lists.any, from std/lists"},
        {"log", "log is math.log, from std/math"},
        {"sin", "sin is math.sin, from std/math"},
        {"cos", "cos is math.cos, from std/math"},
        {"exp", "exp is math.exp, from std/math"},
        {"sys", "process and environment helpers are in std/os; add 'use std/os' first"},
        {"hex", "hex is math.hex, from std/math"},
        {"clamp", "clamp is math.clamp, from std/math"},
        {"lcm", "lcm is math.lcm, from std/math"},
        {"lerp", "lerp is math.lerp, from std/math"},
        {"hypot", "hypot is math.hypot, from std/math"},
        {"radians", "radians is math.radians, from std/math"},
        {"degrees", "degrees is math.degrees, from std/math"},
        {"is_prime", "is_prime is math.is_prime, from std/math"},
        {"log10", "log10 is math.log10, from std/math"},
        {"getattr", "read a key with map[key], or maps.get(map, key)"},
        {"endswith", "endswith is strings.ends_with, from std/strings"},
        {"isalnum", "isalnum is strings.is_alnum, from std/strings"},
        {"isalpha", "isalpha is strings.is_alpha, from std/strings"},
        {"isspace", "isspace is strings.is_space, from std/strings"},
        {"lstrip", "lstrip is strings.trim_start, from std/strings"},
        {"rstrip", "rstrip is strings.trim_end, from std/strings"},
        {"dirname", "dirname is paths.dir, from std/paths"},
        {"splitext", "splitext is paths.split_ext, from std/paths"},
        {"joinpath", "join paths with paths.join, from std/paths"},
        {"exists", "exists is files.exists, from std/files"},
        {"copy", "copy is lists.copy for a list, or io.copy for a file"},
        {"today", "clocks and dates are in std/time; add 'use std/time' first"},
        {"environ", "environment variables are os.env, from std/os"},
        {"padEnd", "padEnd is strings.pad_right, from std/strings"},
        {"findIndex", "findIndex is lists.find_index, from std/lists"},
        {"lastIndexOf", "lastIndexOf is strings.find_last, from std/strings"},
        {"charAt", "a character is slice(text, i, i + 1)"},
        {"substr", "part of a text is slice(text, start, end)"},
        {"Exception", "raise an error with fail(message)"},
        {"new", "Relic has no new; call a function to make a value"},
        {"delete", "remove a list item with remove(list, index), or a map key with remove(map, key)"},
        {"yield", "Relic has no generators"},
        {"async", "Relic has no async"},
    {nullptr, nullptr},
};

const char* pair_note(const Pair* rows, const std::string& name) {
    for (const Pair* p = rows; p->bad; ++p)
        if (name == p->bad) return p->note;
    return nullptr;
}

}  // namespace

const LexHit* lex_mistake(const std::string& grapheme, char next) {
    static LexHit found;
    const LexRow* fallback = nullptr;
    for (const LexRow& r : kLex) {
        if (!r.g) break;
        if (grapheme != r.g) continue;
        if (r.next != 0) {
            if (next == r.next) {
                found = LexHit{r.msg, r.hint, r.extra};
                return &found;
            }
        } else if (!fallback) {
            fallback = &r;
        }
    }
    if (!fallback) return nullptr;
    found = LexHit{fallback->msg, fallback->hint, fallback->extra};
    return &found;
}

bool expect_mistake(const std::string& what, int got_kind, const std::string& got_text, bool has_prev, int prev_kind,
                    const std::string& prev_text, ExpectHit& out) {
    for (const ExpectRow& r : kExpect) {
        if (!r.what) break;
        if (what != r.what) continue;
        if (r.got >= 0 && got_kind != r.got) continue;
        if (r.got_text && r.got_text[0] && got_text != r.got_text) continue;
        if (r.prev >= 0) {
            if (!has_prev || prev_kind != r.prev) continue;
            if (r.prev_text && r.prev_text[0] && prev_text != r.prev_text) continue;
        }
        out.msg = (r.msg && r.msg[0]) ? r.msg : nullptr;
        out.hint = (r.hint && r.hint[0]) ? r.hint : nullptr;
        out.cover_prev = r.cover_prev != 0;
        out.cover_got = r.cover_got != 0;
        return true;
    }
    return false;
}

const char* word_mistake(const std::string& word) { return pair_note(kWords, word); }

bool type_mistake(const std::string& name, const char*& hint) {
    hint = pair_note(kTypes, name);
    return hint != nullptr;
}

const char* name_mistake(const std::string& name) { return pair_note(kNames, name); }

}  // namespace relic::diag
