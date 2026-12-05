#include "zone/menus.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

namespace menus {
namespace {

using iw4::itemDef_s;
using iw4::menuDef_t;
using iw4::MenuEventHandler;
using iw4::MenuEventHandlerSet;
using iw4::Statement_s;
using iw4::windowDef_t;

// ---- the operator table (iw4sp .rdata, RVA 0x3c4a60) ----
const char* const kOps[] = {
    "NOOP", ")", "*", "/", "%", "+", "-", "!", "<", "<=", ">", ">=", "==", "!=", "&&", "||", "(", ",", "&", "|", "~", "<<", ">>",
    "dvarint(static)", "dvarbool(static)", "dvarfloat(static)", "dvarstring(static)", "int", "string", "float", "sin", "cos", "min", "max",
    "milliseconds", "dvarint", "dvarbool", "dvarfloat", "dvarstring", "stat", "ui_active", "flashbanged", "usingvehicle", "missilecam",
    "scoped", "scopedthermal", "scoreboard_visible", "inkillcam", "inkillcamnpc", "player", "getperk", "selecting_location",
    "selecting_direction", "team", "otherteam", "marinesfield", "opforfield", "menuisopen", "writingdata", "inlobby", "inprivateparty",
    "privatepartyhost", "privatepartyhostinlobby", "aloneinparty", "adsjavelin", "weaplockblink", "weapattacktop", "weapattackdirect",
    "weaplocking", "weaplocked", "weaplocktooclose", "weaplockscreenposx", "weaplockscreenposy", "secondsastime", "tablelookup",
    "tablelookupbyrow", "tablegetrownum", "locstring", "localvarint", "localvarbool", "localvarfloat", "localvarstring", "timeleft",
    "secondsascountdown", "gamemsgwndactive", "gametypename", "gametype", "gametypedescription", "scoreatrank", "friendsonline",
    "spectatingclient", "spectatingfree", "statrangeanybitsset", "keybinding", "actionslotusable", "hudfade", "maxrecommendedplayers",
    "acceptinginvite", "isintermission", "gamehost", "partyismissingmappack", "partymissingmappackerror", "anynewmappacks", "amiselected",
    "partystatusstring", "attachedcontrollercount", "issplitscreenonlinepossible", "splitscreenplayercount", "getplayerdata",
    "getplayerdatasplitscreen", "experienceforlevel", "levelforexperience", "isitemunlocked", "isitemunlockedsplitscreen", "debugprint",
    "getplayerdataanybooltrue", "weaponclassnew", "weaponname", "isreloading", "savegameavailable", "unlockeditemcount",
    "unlockeditemcountsplitscreen", "unlockeditem", "unlockeditemsplitscreen", "mailsubject", "mailfrom", "mailreceived", "mailbody",
    "maillootlocalized", "mailgivesloot", "anynewmail", "mailtimetofollowup", "mailloottype", "mailranlottery", "lotterylootlocalized",
    "radarisjammed", "radarjamintensity", "radarisenabled", "isempjammed", "playerads", "weaponheatactive", "weaponheatvalue",
    "weaponheatoverheated", "getsplashtext", "getsplashdescription", "getsplashmaterial", "splashhasicon", "splashrownum",
    "getfocuseditemname", "getfocuseditemx", "getfocuseditemy", "getfocuseditemwidth", "getfocuseditemheight", "getitemx", "getitemy",
    "getitemwidth", "getitemheight", "playlist", "scoreboardexternalmutenotice", "getclientmatchdata", "getclientmatchdatadef",
    "getmapname", "getmapimage", "getmapcustom", "getmigrationstatus", "getplayercardinfo", "isofflineprofileselected", "coopplayer",
    "iscoop", "getpartystatus", "getsearchparams", "gettimeplayed", "isselectedplayerfriend", "getcharbyindex", "getprofiledata",
    "isprofilesignedin", "getwaitpopupstatus", "getnattype", "getlocalizednattype", "getadjustedsafeareahorizontal",
    "getadjustedsafeareavertical", "connectioninfo", "offlineprofilecansave", "allsplitscreenprofilescansave",
    "allsplitscreenprofilesaresignedin", "coopready", "dowehavemappack", "cantogglefullscreen", "cansetresolution",
    "isbasegamelicensevalid", "isprofilesyncedwithcloud", "getstoremismatchmessagegdk", "getpartyinvitedescription", "isgdk",
    "getplatformspecificstring", "issteam",
};
constexpr int kOpCount = static_cast<int>(sizeof(kOps) / sizeof(kOps[0]));
static_assert(kOpCount == 196, "iw4sp has 196 expression operators");
constexpr int OP_RPAREN = 1, OP_LPAREN = 16, OP_COMMA = 17, OP_STATIC_FIRST = 23, OP_FUNC_FIRST = 23, OP_DVARINT = 35;

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool ieq(const std::string& a, const char* b) {
    size_t n = std::strlen(b);
    if (a.size() != n) return false;
    for (size_t i = 0; i < n; i++)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
    return true;
}

// Item types whose typeData is an editFieldDef_s (the loader's mask 0xC74E11).
bool isEditType(int t) { return t >= 0 && t <= 23 && ((0xC74E11u >> t) & 1); }
// Whether the loader reads typeData for an item of this type.
bool hasTypeData(int t) { return t == 6 || t == 12 || t == 13 || t == 20 || t == 21 || isEditType(t); }

// ---- owned memory ----
struct Arena {
    std::vector<std::unique_ptr<uint8_t[]>> blocks;
    void* raw(size_t n) {
        blocks.push_back(std::make_unique<uint8_t[]>(n ? n : 1));  // zeroed
        return blocks.back().get();
    }
    template <class T>
    T* make(size_t n = 1) {
        return static_cast<T*>(raw(sizeof(T) * n));
    }
    const char* str(const std::string& s) {
        char* p = static_cast<char*>(raw(s.size() + 1));
        std::memcpy(p, s.data(), s.size());
        return p;
    }
};

// ---- lexer ----
struct Tok {
    enum Type { End, Name, Number, String, Punct } type = End;
    std::string s;
    int line = 0;
    int file = 0;
    bool bol = false;  // first token of its (logical) line
};

struct ParseError : std::runtime_error {
    int line, file;
    ParseError(const std::string& m, const Tok& t) : std::runtime_error(m), line(t.line), file(t.file) {}
    ParseError(const std::string& m, int l, int f) : std::runtime_error(m), line(l), file(f) {}
};

void lex(const std::string& src, int file, std::vector<Tok>& out) {
    size_t i = 0, n = src.size();
    int line = 1;
    bool bol = true;
    while (i < n) {
        char c = src[i];
        if (c == '\n') {
            line++, bol = true, i++;
            continue;
        }
        if (c == '\\' && i + 1 < n && (src[i + 1] == '\n' || (src[i + 1] == '\r' && i + 2 < n && src[i + 2] == '\n'))) {
            i += src[i + 1] == '\n' ? 2 : 3;  // line continuation: the logical line goes on
            line++;
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(c))) {
            i++;
            continue;
        }
        if (c == '/' && i + 1 < n && src[i + 1] == '/') {
            while (i < n && src[i] != '\n') i++;
            continue;
        }
        if (c == '/' && i + 1 < n && src[i + 1] == '*') {
            i += 2;
            while (i + 1 < n && !(src[i] == '*' && src[i + 1] == '/')) {
                if (src[i] == '\n') line++, bol = true;
                i++;
            }
            i += 2;
            continue;
        }
        Tok t;
        t.line = line, t.file = file, t.bol = bol;
        bol = false;
        if (c == '"') {
            t.type = Tok::String;
            i++;
            while (i < n && src[i] != '"') {
                if (src[i] == '\\' && i + 1 < n) {
                    char e = src[i + 1];
                    if (e == '"' || e == '\\') t.s += e, i += 2;
                    else if (e == 'n') t.s += '\n', i += 2;
                    else if (e == 't') t.s += '\t', i += 2;
                    else t.s += src[i++];
                    continue;
                }
                if (src[i] == '\n') line++;
                t.s += src[i++];
            }
            i++;
        } else if (std::isdigit(static_cast<unsigned char>(c)) || (c == '.' && i + 1 < n && std::isdigit(static_cast<unsigned char>(src[i + 1])))) {
            t.type = Tok::Number;
            if (c == '0' && i + 1 < n && (src[i + 1] == 'x' || src[i + 1] == 'X')) {
                t.s = src.substr(i, 2), i += 2;
                while (i < n && std::isxdigit(static_cast<unsigned char>(src[i]))) t.s += src[i++];
            } else {
                while (i < n && (std::isdigit(static_cast<unsigned char>(src[i])) || src[i] == '.')) t.s += src[i++];
                if (i < n && (src[i] == 'e' || src[i] == 'E') && i + 1 < n &&
                    (std::isdigit(static_cast<unsigned char>(src[i + 1])) || ((src[i + 1] == '-' || src[i + 1] == '+') && i + 2 < n && std::isdigit(static_cast<unsigned char>(src[i + 2]))))) {
                    t.s += src[i++];
                    t.s += src[i++];
                    while (i < n && std::isdigit(static_cast<unsigned char>(src[i]))) t.s += src[i++];
                }
                if (i < n && (src[i] == 'f' || src[i] == 'F') && t.s.find('.') != std::string::npos) i++;
            }
        } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            t.type = Tok::Name;
            while (i < n && (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_')) t.s += src[i++];
        } else {
            t.type = Tok::Punct;
            static const char* const two[] = {"&&", "||", "<=", ">=", "==", "!=", "<<", ">>", "##"};
            t.s = std::string(1, c);
            for (const char* p : two)
                if (i + 1 < n && src[i] == p[0] && src[i + 1] == p[1]) t.s = p;
            i += t.s.size();
        }
        out.push_back(std::move(t));
    }
}

// ---- preprocessor ----
struct Macro {
    bool func = false;
    std::vector<std::string> params;
    std::vector<Tok> body;
};

class Preprocessor {
public:
    std::vector<std::string> files;
    std::vector<Tok> result;
    IncludeFn include;
    std::vector<std::string>* warnings = nullptr;

    void run(const std::string& text, const std::string& path, int depth) {
        if (depth > 32) throw ParseError("#include nested too deeply", 0, 0);
        const int fi = static_cast<int>(files.size());
        files.push_back(path);
        std::vector<Tok> toks;
        lex(text, fi, toks);
        struct Cond {
            bool active, taken, parent;
        };
        std::vector<Cond> conds;
        auto active = [&] { return conds.empty() || conds.back().active; };
        std::vector<Tok> pending;
        for (size_t i = 0; i < toks.size();) {
            const Tok& t = toks[i];
            if (t.type == Tok::Punct && t.s == "#" && t.bol) {
                std::vector<Tok> d;
                size_t j = i + 1;
                while (j < toks.size() && !toks[j].bol) d.push_back(toks[j++]);
                i = j;
                if (d.empty()) continue;
                const std::string k = d[0].s;
                if (k == "ifdef" || k == "ifndef") {
                    bool def = d.size() > 1 && macros_.count(d[1].s);
                    bool on = active() && (k == "ifdef" ? def : !def);
                    conds.push_back({on, on, active()});
                } else if (k == "if") {
                    bool on = active() && evalIf(std::vector<Tok>(d.begin() + 1, d.end()), d[0]);
                    conds.push_back({on, on, active()});
                } else if (k == "elif") {
                    if (conds.empty()) throw ParseError("#elif without #if", d[0]);
                    Cond& c = conds.back();
                    bool on = c.parent && !c.taken && evalIf(std::vector<Tok>(d.begin() + 1, d.end()), d[0]);
                    c.active = on;
                    c.taken = c.taken || on;
                } else if (k == "else") {
                    if (conds.empty()) throw ParseError("#else without #if", d[0]);
                    Cond& c = conds.back();
                    c.active = c.parent && !c.taken;
                    c.taken = true;
                } else if (k == "endif") {
                    if (conds.empty()) throw ParseError("#endif without #if", d[0]);
                    conds.pop_back();
                } else if (!active()) {
                } else if (k == "define") {
                    flush(pending);
                    define(d);
                } else if (k == "undef") {
                    flush(pending);
                    if (d.size() > 1) macros_.erase(d[1].s);
                } else if (k == "include") {
                    flush(pending);
                    std::string name;
                    if (d.size() > 1 && d[1].type == Tok::String) name = d[1].s;
                    else
                        for (size_t q = 2; q < d.size() && d[q].s != ">"; q++) name += d[q].s;
                    std::string body, resolved;
                    if (include && include(name, path, body, resolved)) {
                        run(body, resolved, depth + 1);
                    } else if (lower(std::filesystem::path(name).filename().string()) == "menudef.h") {
                        run(builtinMenuDef(), "<built-in ui/menudef.h>", depth + 1);
                    } else {
                        throw ParseError("#include \"" + name + "\": file not found", d[0]);
                    }
                } else if (k == "pragma" || k == "line" || k == "error" || k == "warning") {
                    if (k == "error") throw ParseError("#error", d[0]);
                } else {
                    throw ParseError("unknown directive #" + k, d[0]);
                }
                continue;
            }
            if (active()) pending.push_back(t);
            i++;
        }
        if (!conds.empty()) throw ParseError("#if without #endif", toks.empty() ? 0 : toks.back().line, fi);
        flush(pending);
    }

private:
    std::map<std::string, Macro> macros_;

    void flush(std::vector<Tok>& pending) {
        if (pending.empty()) return;
        std::set<std::string> hide;
        std::vector<Tok> e = expand(pending, hide);
        result.insert(result.end(), e.begin(), e.end());
        pending.clear();
    }
    void define(const std::vector<Tok>& d) {
        if (d.size() < 2 || d[1].type != Tok::Name) throw ParseError("#define without a name", d[0]);
        Macro m;
        size_t b = 2;
        // function-like only when '(' follows the name with no space; the lexer drops spacing,
        // so treat "NAME(" followed by names/commas and ')' as a parameter list.
        if (d.size() > 2 && d[2].s == "(" && d[2].line == d[1].line) {
            size_t j = 3;
            bool ok = true;
            std::vector<std::string> ps;
            while (j < d.size() && d[j].s != ")") {
                if (d[j].type == Tok::Name) ps.push_back(d[j].s);
                else if (d[j].s != "," && d[j].s != ".") ok = false;
                j++;
            }
            if (ok && j < d.size()) {
                m.func = true;
                m.params = ps;
                b = j + 1;
            }
        }
        m.body.assign(d.begin() + b, d.end());
        macros_[d[1].s] = std::move(m);
    }
    std::vector<Tok> expand(const std::vector<Tok>& in, const std::set<std::string>& hide) {
        std::vector<Tok> out;
        for (size_t i = 0; i < in.size(); i++) {
            const Tok& t = in[i];
            auto it = t.type == Tok::Name ? macros_.find(t.s) : macros_.end();
            if (it == macros_.end() || hide.count(t.s)) {
                out.push_back(t);
                continue;
            }
            const Macro& m = it->second;
            std::vector<std::vector<Tok>> args;
            if (m.func) {
                if (i + 1 >= in.size() || in[i + 1].s != "(") {
                    out.push_back(t);
                    continue;
                }
                size_t j = i + 2;
                int depth = 0;
                args.emplace_back();
                for (; j < in.size(); j++) {
                    const std::string& s = in[j].s;
                    if (in[j].type == Tok::Punct && s == "(") depth++;
                    if (in[j].type == Tok::Punct && s == ")") {
                        if (depth == 0) break;
                        depth--;
                    }
                    if (in[j].type == Tok::Punct && s == "," && depth == 0) {
                        args.emplace_back();
                        continue;
                    }
                    args.back().push_back(in[j]);
                }
                if (j >= in.size()) throw ParseError("unterminated call of macro " + t.s, t);
                if (args.size() == 1 && args[0].empty() && m.params.empty()) args.clear();
                if (args.size() != m.params.size())
                    throw ParseError("macro " + t.s + " takes " + std::to_string(m.params.size()) + " argument(s), got " + std::to_string(args.size()), t);
                i = j;
            }
            std::vector<Tok> body = substitute(m, args, hide, t);
            std::set<std::string> h2 = hide;
            h2.insert(t.s);
            std::vector<Tok> e = expand(body, h2);
            out.insert(out.end(), e.begin(), e.end());
        }
        return out;
    }
    std::vector<Tok> substitute(const Macro& m, const std::vector<std::vector<Tok>>& args, const std::set<std::string>& hide, const Tok& at) {
        auto param = [&](const Tok& t) -> int {
            if (t.type != Tok::Name) return -1;
            for (size_t k = 0; k < m.params.size(); k++)
                if (m.params[k] == t.s) return static_cast<int>(k);
            return -1;
        };
        std::vector<Tok> out;
        for (size_t k = 0; k < m.body.size(); k++) {
            Tok t = m.body[k];
            if (t.type == Tok::Punct && t.s == "#" && k + 1 < m.body.size() && param(m.body[k + 1]) >= 0) {
                Tok s;
                s.type = Tok::String;
                for (const Tok& a : args[param(m.body[k + 1])]) s.s += (s.s.empty() ? "" : " ") + a.s;
                s.line = at.line, s.file = at.file;
                out.push_back(s);
                k++;
                continue;
            }
            if (t.type == Tok::Punct && t.s == "##" && !out.empty() && k + 1 < m.body.size()) {
                const Tok& nx = m.body[k + 1];
                const int p = param(nx);
                std::vector<Tok> rhs = p >= 0 ? args[p] : std::vector<Tok>{nx};
                if (!rhs.empty()) {
                    Tok& l = out.back();
                    l.s += rhs[0].s;
                    if (l.type == Tok::Punct || l.type == Tok::Number) l.type = rhs[0].type == Tok::Name ? Tok::Name : l.type;
                    out.insert(out.end(), rhs.begin() + 1, rhs.end());
                }
                k++;
                continue;
            }
            const int p = param(t);
            if (p >= 0) {
                const bool pasted = k + 1 < m.body.size() && m.body[k + 1].s == "##";
                std::vector<Tok> a = pasted ? args[p] : expand(args[p], hide);
                out.insert(out.end(), a.begin(), a.end());
                continue;
            }
            t.line = at.line, t.file = at.file;
            out.push_back(t);
        }
        return out;
    }
    bool evalIf(std::vector<Tok> d, const Tok& at) {
        std::vector<Tok> r;
        for (size_t k = 0; k < d.size(); k++) {
            if (d[k].type == Tok::Name && d[k].s == "defined") {
                std::string n;
                if (k + 1 < d.size() && d[k + 1].s == "(" && k + 3 < d.size()) n = d[k + 2].s, k += 3;
                else if (k + 1 < d.size()) n = d[k + 1].s, k += 1;
                Tok v;
                v.type = Tok::Number;
                v.s = macros_.count(n) ? "1" : "0";
                r.push_back(v);
                continue;
            }
            r.push_back(d[k]);
        }
        std::set<std::string> hide;
        r = expand(r, hide);
        size_t pos = 0;
        long long v = condExpr(r, pos, at);
        return v != 0;
    }
    // integer constant expression (C precedence)
    long long condExpr(const std::vector<Tok>& t, size_t& p, const Tok& at, int minPrec = 0) {
        long long l = condUnary(t, p, at);
        for (;;) {
            if (p >= t.size() || t[p].type != Tok::Punct) return l;
            const std::string op = t[p].s;
            static const std::map<std::string, int> prec = {{"||", 1}, {"&&", 2}, {"|", 3}, {"^", 4}, {"&", 5}, {"==", 6}, {"!=", 6},
                                                            {"<", 7}, {">", 7}, {"<=", 7}, {">=", 7}, {"<<", 8}, {">>", 8}, {"+", 9},
                                                            {"-", 9}, {"*", 10}, {"/", 10}, {"%", 10}};
            auto it = prec.find(op);
            if (it == prec.end() || it->second < minPrec) return l;
            p++;
            long long r = condExpr(t, p, at, it->second + 1);
            if (op == "||") l = l || r;
            else if (op == "&&") l = l && r;
            else if (op == "|") l |= r;
            else if (op == "^") l ^= r;
            else if (op == "&") l &= r;
            else if (op == "==") l = l == r;
            else if (op == "!=") l = l != r;
            else if (op == "<") l = l < r;
            else if (op == ">") l = l > r;
            else if (op == "<=") l = l <= r;
            else if (op == ">=") l = l >= r;
            else if (op == "<<") l <<= r;
            else if (op == ">>") l >>= r;
            else if (op == "+") l += r;
            else if (op == "-") l -= r;
            else if (op == "*") l *= r;
            else if (op == "/") l = r ? l / r : 0;
            else if (op == "%") l = r ? l % r : 0;
        }
    }
    long long condUnary(const std::vector<Tok>& t, size_t& p, const Tok& at) {
        if (p >= t.size()) throw ParseError("bad #if expression", at);
        const Tok& k = t[p++];
        if (k.type == Tok::Punct && k.s == "!") return !condUnary(t, p, at);
        if (k.type == Tok::Punct && k.s == "-") return -condUnary(t, p, at);
        if (k.type == Tok::Punct && k.s == "~") return ~condUnary(t, p, at);
        if (k.type == Tok::Punct && k.s == "(") {
            long long v = condExpr(t, p, at);
            if (p < t.size() && t[p].s == ")") p++;
            return v;
        }
        if (k.type == Tok::Number) return std::strtoll(k.s.c_str(), nullptr, 0);
        return 0;  // unknown names are 0
    }
};

// ---- parser ----
constexpr uint32_t kStaticFlagBits[] = {0x100000, 0x200000, 0x400000, 0x800000, 0x1000000, 0x2000000, 0x4000000, 0x10000000, 0x20000000, 0x40000000, 0x80000000};
const char* const kStaticFlagNames[] = {"decoration", "horizontalscroll", "screenSpace", "autowrapped", "popup", "outOfBoundsClick",
                                        "legacySplitScreenScale", "hiddenDuringFlashbang", "hiddenDuringScope", "hiddenDuringUI", "textOnlyFocus"};
constexpr uint32_t kKnownStatic = 0x100000 | 0x200000 | 0x400000 | 0x800000 | 0x1000000 | 0x2000000 | 0x4000000 | 0x10000000 | 0x20000000 | 0x40000000 | 0x80000000;
constexpr int kDynVisible = 0x4, kDynForecolor = 0x10000;
const char* const kFloatTargets[] = {"rect X", "rect Y", "rect W", "rect H", "forecolor R", "forecolor G", "forecolor B", "forecolor RGB", "forecolor A",
                                     "glowcolor R", "glowcolor G", "glowcolor B", "glowcolor RGB", "glowcolor A", "backcolor R", "backcolor G",
                                     "backcolor B", "backcolor RGB", "backcolor A"};
const char* const kDvarFlagKeys[] = {"enableDvar", "disableDvar", "showDvar", "hideDvar", "focusDvar"};

void initWindow(windowDef_t& w) {
    for (float& c : w.foreColor) c = 1.0f;
}
void initMenu(menuDef_t& m) {
    initWindow(m.window);
    m.cursorItem[0] = -1;
    m.fadeCycle = 1;
    m.fadeClamp = 1.0f;
    m.fadeAmount = 0.1f;
}
void initItem(itemDef_s& it) {
    initWindow(it.window);
    it.textscale = 0.55f;
}

class Parser {
public:
    Parser(const std::vector<Tok>& t, const std::vector<std::string>& files, Arena& a, File& f) : t_(t), files_(files), a_(a), f_(f) {
        if (!t_.empty()) end_.line = t_.back().line, end_.file = t_.back().file;
    }

    void parseFile() {
        while (!atEnd()) {
            const Tok& k = next();
            if (k.type == Tok::Punct && (k.s == "{" || k.s == "}")) continue;  // the file's outer braces
            if (k.type == Tok::Name && ieq(k.s, "menuDef")) {
                f_.menus.push_back(parseMenu());
            } else if (k.type == Tok::Name && ieq(k.s, "assetGlobalDef")) {
                skipBlock();
            } else if (k.type == Tok::Name && ieq(k.s, "loadMenu")) {
                skipBlock();
                warn(k, "loadMenu is for menu lists (.txt); ignored in a .menu file");
            } else {
                throw ParseError("expected menuDef, got '" + k.s + "'", k);
            }
        }
    }

private:
    const std::vector<Tok>& t_;
    const std::vector<std::string>& files_;
    Arena& a_;
    File& f_;
    size_t p_ = 0;
    Tok end_;
    // the menu being parsed
    menuDef_t* menu_ = nullptr;
    iw4::ExpressionSupportingData* sd_ = nullptr;
    std::vector<std::string> staticDvars_;
    std::set<std::string> materials_;

    bool atEnd() const { return p_ >= t_.size(); }
    const Tok& peek(size_t k = 0) const { return p_ + k < t_.size() ? t_[p_ + k] : end_; }
    const Tok& next() {
        if (atEnd()) throw ParseError("unexpected end of file", end_);
        return t_[p_++];
    }
    bool isPunct(const Tok& t, const char* s) const { return t.type == Tok::Punct && t.s == s; }
    void expect(const char* s) {
        const Tok& t = next();
        if (!isPunct(t, s)) throw ParseError(std::string("expected '") + s + "', got '" + t.s + "'", t);
    }
    void warn(const Tok& t, const std::string& m) {
        f_.warnings.push_back(files_[t.file] + ":" + std::to_string(t.line) + ": " + m);
    }
    void skipBlock() {
        expect("{");
        int depth = 1;
        while (depth) {
            const Tok& t = next();
            if (isPunct(t, "{")) depth++;
            if (isPunct(t, "}")) depth--;
        }
    }

    static double numberText(const std::string& s) {
        if (s.size() > 1 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) return double(std::strtoll(s.c_str(), nullptr, 16));
        return std::strtod(s.c_str(), nullptr);
    }
    // numbers: N, -N, or a constant "( expression )"
    double constExpr(int minPrec = 0) {
        double l = constUnary();
        for (;;) {
            const Tok& t = peek();
            if (t.type != Tok::Punct) return l;
            int prec = t.s == "+" || t.s == "-" ? 1 : t.s == "*" || t.s == "/" || t.s == "%" ? 2 : 0;
            if (!prec || prec < minPrec) return l;
            const std::string op = next().s;
            double r = constExpr(prec + 1);
            if (op == "+") l += r;
            else if (op == "-") l -= r;
            else if (op == "*") l *= r;
            else if (op == "/") l = r != 0 ? l / r : 0;
            else l = r != 0 ? std::fmod(l, r) : 0;
        }
    }
    double constUnary() {
        const Tok& t = next();
        if (isPunct(t, "-")) return -constUnary();
        if (isPunct(t, "+")) return constUnary();
        if (isPunct(t, "(")) {
            double v = constExpr();
            expect(")");
            return v;
        }
        if (t.type == Tok::Number) return numberText(t.s);
        throw ParseError("expected a number, got '" + t.s + "'", t);
    }
    double num() {
        const Tok& t = peek();
        if (isPunct(t, "(")) {
            next();
            double v = constExpr();
            expect(")");
            return v;
        }
        if (isPunct(t, "-")) {
            next();
            return -num();
        }
        if (t.type == Tok::Number) return numberText(next().s);
        throw ParseError("expected a number, got '" + t.s + "'", t);
    }
    float fnum() { return static_cast<float>(num()); }
    int inum() { return static_cast<int>(std::lround(num())); }
    bool numberNext() const {
        const Tok& t = peek();
        return t.type == Tok::Number || isPunct(t, "(") || (isPunct(t, "-") && peek(1).type == Tok::Number);
    }
    std::string str() {
        const Tok& t = next();
        if (t.type == Tok::String || t.type == Tok::Name || t.type == Tok::Number) return t.s;
        if (isPunct(t, "-") && peek().type == Tok::Number) return "-" + next().s;
        throw ParseError("expected a string, got '" + t.s + "'", t);
    }
    const char* cstr() { return a_.str(str()); }
    iw4::Material* material(const std::string& name) {
        if (name.empty()) return nullptr;
        iw4::Material* m = a_.make<iw4::Material>();
        m->info.name = a_.str(name);
        materials_.insert(name);
        return m;
    }
    void color(float* c) {
        for (int i = 0; i < 4; i++) c[i] = fnum();
    }
    void rect(iw4::rectDef_s& r) {
        r.x = fnum(), r.y = fnum(), r.w = fnum(), r.h = fnum();
        if (numberNext()) {
            r.horzAlign = static_cast<char>(inum());
            r.vertAlign = static_cast<char>(inum());
        }
    }

    // ---- expressions ----
    int staticDvar(const std::string& name) {
        for (size_t i = 0; i < staticDvars_.size(); i++)
            if (staticDvars_[i] == name) return static_cast<int>(i);
        staticDvars_.push_back(name);
        return static_cast<int>(staticDvars_.size() - 1);
    }
    static int funcOp(const std::string& name) {
        static const std::map<std::string, int> m = [] {
            std::map<std::string, int> r;
            for (int i = OP_FUNC_FIRST + 4; i < kOpCount; i++) r[kOps[i]] = i;
            return r;
        }();
        auto it = m.find(lower(name));
        return it == m.end() ? -1 : it->second;
    }
    Statement_s* makeStatement(const std::vector<Tok>& toks, const Tok& at) {
        std::vector<iw4::expressionEntry> e;
        bool usesStatic = false;
        auto op = [&](int o) {
            iw4::expressionEntry x{};
            x.type = 0;
            x.data.op = static_cast<iw4::operationEnum>(o);
            e.push_back(x);
        };
        auto operandInt = [&](int v) {
            iw4::expressionEntry x{};
            x.type = 1;
            x.data.operand.dataType = iw4::VAL_INT;
            x.data.operand.internals.intVal = v;
            e.push_back(x);
        };
        auto operandNum = [&](const std::string& s, bool neg) {
            iw4::expressionEntry x{};
            x.type = 1;
            const bool isFloat = s.rfind("0x", 0) != 0 && s.find_first_of(".eE") != std::string::npos;
            if (isFloat) {
                x.data.operand.dataType = iw4::VAL_FLOAT;
                x.data.operand.internals.floatVal = static_cast<float>(std::strtod(s.c_str(), nullptr)) * (neg ? -1.0f : 1.0f);
            } else {
                x.data.operand.dataType = iw4::VAL_INT;
                const long long v = std::strtoll(s.c_str(), nullptr, 0);
                x.data.operand.internals.intVal = static_cast<int>(neg ? -v : v);
            }
            e.push_back(x);
        };
        auto operandStr = [&](const std::string& s) {
            iw4::expressionEntry x{};
            x.type = 1;
            x.data.operand.dataType = iw4::VAL_STRING;
            x.data.operand.internals.stringVal.string = a_.str(s);
            e.push_back(x);
        };
        static const std::map<std::string, int> punct = [] {
            std::map<std::string, int> r;
            for (int i = 1; i < OP_STATIC_FIRST; i++) r[kOps[i]] = i;
            return r;
        }();
        bool wantOperand = true;
        for (size_t k = 0; k < toks.size(); k++) {
            const Tok& t = toks[k];
            if (t.type == Tok::Punct) {
                auto it = punct.find(t.s);
                if (it == punct.end()) throw ParseError("unknown operator '" + t.s + "' in an expression", t);
                op(it->second);
                wantOperand = it->second != OP_RPAREN;
                continue;
            }
            if (t.type == Tok::Name) {
                const std::string l = lower(t.s);
                const bool call = k + 1 < toks.size() && isPunct(toks[k + 1], "(");
                const int dvarKind = l == "dvarint" ? 0 : l == "dvarbool" ? 1 : l == "dvarfloat" ? 2 : l == "dvarstring" ? 3 : -1;
                if (dvarKind >= 0 && call && k + 3 < toks.size() && toks[k + 2].type != Tok::Punct && isPunct(toks[k + 3], ")")) {
                    op(OP_STATIC_FIRST + dvarKind);
                    operandInt(staticDvar(toks[k + 2].s));
                    usesStatic = true;
                    k += 2;  // the ')' is its own entry
                    wantOperand = false;
                    continue;
                }
                const int f = funcOp(t.s);
                if (f >= 0 && call) {
                    op(f);
                    k++;
                    wantOperand = true;
                    continue;
                }
                operandStr(t.s);
                wantOperand = false;
                continue;
            }
            if (t.type == Tok::Number) operandNum(t.s, false);
            else operandStr(t.s);
            wantOperand = false;
        }
        if (e.empty()) throw ParseError("empty expression", at);
        Statement_s* s = a_.make<Statement_s>();
        s->numEntries = static_cast<int>(e.size());
        s->entries = a_.make<iw4::expressionEntry>(e.size());
        std::copy(e.begin(), e.end(), s->entries);
        s->supportingData = usesStatic ? sd_ : nullptr;
        return s;
    }
    // "( ... )": the tokens from the '(' up to its matching ')', without that ')'.
    // An expression's tokens: up to ';' (consumed), '{' or '}' (not), or the end of the line
    // outside parentheses. Expressions hold none of those, so they end it whatever the nesting.
    std::vector<Tok> exprTokens() {
        std::vector<Tok> toks;
        int depth = 0;
        for (;;) {
            if (atEnd()) break;
            const Tok& t = peek();
            if (isPunct(t, "}") || isPunct(t, "{")) break;
            if (!toks.empty() && t.bol && depth <= 0) break;
            next();
            if (isPunct(t, ";")) break;
            if (isPunct(t, "(")) depth++;
            if (isPunct(t, ")")) depth--;
            toks.push_back(t);
        }
        return toks;
    }
    // when / exp / if: "( ... )" around the whole expression is stored without its last ')'
    // (the game's form: '(' kept, the matching ')' dropped); anything else is stored as written.
    Statement_s* parenExpr() {
        const Tok at = peek();
        std::vector<Tok> toks = exprTokens();
        if (toks.size() >= 2 && isPunct(toks.front(), "(") && isPunct(toks.back(), ")")) {
            int depth = 0;
            size_t close = 0;
            for (size_t i = 0; i < toks.size(); i++) {
                if (isPunct(toks[i], "(")) depth++;
                if (isPunct(toks[i], ")") && --depth == 0) {
                    close = i;
                    break;
                }
            }
            if (close == toks.size() - 1) toks.pop_back();
        }
        return makeStatement(toks, at);
    }
    // setLocalVar* values: all tokens kept.
    Statement_s* exprToSemicolon() {
        const Tok at = peek();
        return makeStatement(exprTokens(), at);
    }

    // ---- scripts ----
    static std::string scriptToken(const Tok& t) { return t.s.size() != 1 ? "\"" + t.s + "\" " : t.s + " "; }
    MenuEventHandler* handler(int type) {
        MenuEventHandler* h = a_.make<MenuEventHandler>();
        h->eventType = static_cast<char>(type);
        return h;
    }
    MenuEventHandlerSet* makeSet(const std::vector<MenuEventHandler*>& list) {
        MenuEventHandlerSet* s = a_.make<MenuEventHandlerSet>();
        s->eventHandlerCount = static_cast<int>(list.size());
        s->eventHandlers = a_.make<MenuEventHandler*>(list.size());
        std::copy(list.begin(), list.end(), s->eventHandlers);
        return s;
    }
    static bool isKeyword(const Tok& t, const char* k) { return t.type == Tok::Name && ieq(t.s, k); }
    void ifChain(std::vector<MenuEventHandler*>& list) {
        next();  // if
        Statement_s* cond = parenExpr();
        MenuEventHandler* h = handler(1);
        h->eventData.conditionalScript = a_.make<iw4::ConditionalScript>();
        h->eventData.conditionalScript->eventExpression = cond;
        h->eventData.conditionalScript->eventHandlerSet = handlerSet();
        list.push_back(h);
        if (isKeyword(peek(), "else")) elseBranch(list);
    }
    void elseBranch(std::vector<MenuEventHandler*>& list) {
        next();  // else
        MenuEventHandler* h = handler(2);
        if (isKeyword(peek(), "if")) {
            std::vector<MenuEventHandler*> sub;
            ifChain(sub);
            h->eventData.elseScript = makeSet(sub);
        } else {
            h->eventData.elseScript = handlerSet();
        }
        list.push_back(h);
    }
    MenuEventHandlerSet* handlerSet() {
        expect("{");
        std::vector<MenuEventHandler*> list;
        std::string acc;
        auto flush = [&] {
            if (acc.empty()) return;
            MenuEventHandler* h = handler(0);
            h->eventData.unconditionalScript = a_.str(acc);
            list.push_back(h);
            acc.clear();
        };
        for (;;) {
            const Tok& t = peek();
            if (isPunct(t, "}")) {
                next();
                break;
            }
            if (isKeyword(t, "if")) {
                flush();
                ifChain(list);
                continue;
            }
            if (isKeyword(t, "else")) {
                flush();
                elseBranch(list);
                continue;
            }
            if (t.type == Tok::Name && lower(t.s).rfind("setlocalvar", 0) == 0) {
                const std::string k = lower(t.s).substr(11);
                const int type = k == "bool" ? 3 : k == "int" ? 4 : k == "float" ? 5 : k == "string" ? 6 : -1;
                if (type > 0) {
                    flush();
                    next();
                    MenuEventHandler* h = handler(type);
                    h->eventData.setLocalVarData = a_.make<iw4::SetLocalVarData>();
                    h->eventData.setLocalVarData->localVarName = cstr();
                    h->eventData.setLocalVarData->expression = exprToSemicolon();
                    list.push_back(h);
                    continue;
                }
            }
            acc += scriptToken(next());
        }
        flush();
        return makeSet(list);
    }
    // enableDvar { ... } and the like: a plain script string.
    const char* scriptString() {
        expect("{");
        std::string s;
        for (;;) {
            const Tok& t = next();
            if (isPunct(t, "}")) break;
            s += scriptToken(t);
        }
        return a_.str(s);
    }
    void keyHandler(iw4::ItemKeyHandler*& head, int key) {
        iw4::ItemKeyHandler* k = a_.make<iw4::ItemKeyHandler>();
        k->key = key;
        k->action = handlerSet();
        iw4::ItemKeyHandler** at = &head;
        while (*at) at = &(*at)->next;
        *at = k;
    }
    int keyArg() {
        const std::string s = str();
        return s.empty() ? 0 : static_cast<unsigned char>(s[0]);
    }

    // ---- window keywords shared by menus and items ----
    bool windowKeyword(windowDef_t& w, const Tok& k) {
        const std::string& s = k.s;
        if (ieq(s, "name")) w.name = cstr();
        else if (ieq(s, "group")) w.group = cstr();
        else if (ieq(s, "style")) w.style = inum();
        else if (ieq(s, "border")) w.border = inum();
        else if (ieq(s, "borderSize")) w.borderSize = fnum();
        else if (ieq(s, "ownerdrawFlag")) w.ownerDrawFlags |= inum();
        else if (ieq(s, "forecolor")) color(w.foreColor), w.dynamicFlags[0] |= kDynForecolor;
        else if (ieq(s, "backcolor")) color(w.backColor);
        else if (ieq(s, "bordercolor")) color(w.borderColor);
        else if (ieq(s, "outlinecolor")) color(w.outlineColor);
        else if (ieq(s, "disablecolor")) color(w.disableColor);
        else if (ieq(s, "background")) w.background = material(str());
        else if (ieq(s, "staticFlags")) w.staticFlags = static_cast<int>(static_cast<long long>(num()));
        else if (ieq(s, "dynamicFlags")) w.dynamicFlags[0] = static_cast<int>(static_cast<long long>(num()));
        else {
            for (size_t i = 0; i < std::size(kStaticFlagNames); i++)
                if (ieq(s, kStaticFlagNames[i])) {
                    w.staticFlags |= static_cast<int>(kStaticFlagBits[i]);
                    if (numberNext() && inum() == 0) w.staticFlags &= ~static_cast<int>(kStaticFlagBits[i]);
                    return true;
                }
            return false;
        }
        return true;
    }

    // ---- menus ----
    menuDef_t* parseMenu() {
        const Tok& start = t_[p_ - 1];
        menuDef_t* m = a_.make<menuDef_t>();
        initMenu(*m);
        menu_ = m;
        sd_ = a_.make<iw4::ExpressionSupportingData>();
        staticDvars_.clear();
        std::vector<itemDef_s*> items;
        expect("{");
        for (;;) {
            const Tok& k = next();
            if (isPunct(k, "}")) break;
            if (k.type != Tok::Name) throw ParseError("expected a menu keyword, got '" + k.s + "'", k);
            const std::string& s = k.s;
            if (ieq(s, "itemDef")) items.push_back(parseItem());
            else if (windowKeyword(m->window, k)) {
            } else if (ieq(s, "rect")) rect(m->window.rect);
            else if (ieq(s, "ownerdraw")) m->window.ownerDraw = inum();
            else if (ieq(s, "font")) m->font = cstr();
            else if (ieq(s, "fullscreen")) m->fullScreen = inum();
            else if (ieq(s, "fadeCycle")) m->fadeCycle = inum();
            else if (ieq(s, "fadeClamp")) m->fadeClamp = fnum();
            else if (ieq(s, "fadeAmount")) m->fadeAmount = fnum();
            else if (ieq(s, "fadeInAmount")) m->fadeInAmount = fnum();
            else if (ieq(s, "blurWorld")) m->blurRadius = fnum();
            else if (ieq(s, "allowedBinding")) m->allowedBinding = cstr();
            else if (ieq(s, "soundloop")) m->soundName = cstr();
            else if (ieq(s, "imageTrack")) m->imageTrack = inum();
            else if (ieq(s, "focuscolor")) color(m->focusColor);
            else if (ieq(s, "onOpen")) m->onOpen = handlerSet();
            else if (ieq(s, "onClose")) m->onClose = handlerSet();
            else if (ieq(s, "onRequestClose")) m->onCloseRequest = handlerSet();
            else if (ieq(s, "onESC")) m->onESC = handlerSet();
            else if (ieq(s, "execKey")) keyHandler(m->onKey, keyArg());
            else if (ieq(s, "execKeyInt")) keyHandler(m->onKey, inum());
            else if (ieq(s, "visible")) {
                if (isKeyword(peek(), "when")) next(), m->visibleExp = parenExpr();
                else if (inum()) m->window.dynamicFlags[0] |= kDynVisible;
                else m->window.dynamicFlags[0] &= ~kDynVisible;
            } else if (ieq(s, "exp")) {
                const Tok& what = next();
                if (ieq(what.s, "rect")) {
                    const std::string c = lower(str());
                    Statement_s** slot = c == "x" ? &m->rectXExp : c == "y" ? &m->rectYExp : c == "w" ? &m->rectWExp : c == "h" ? &m->rectHExp : nullptr;
                    if (!slot) throw ParseError("exp rect takes X, Y, W or H", what);
                    *slot = parenExpr();
                } else if (ieq(what.s, "openSound")) {
                    m->openSoundExp = parenExpr();
                } else if (ieq(what.s, "closeSound")) {
                    m->closeSoundExp = parenExpr();
                } else {
                    throw ParseError("unknown menu expression 'exp " + what.s + "'", what);
                }
            } else if (ieq(s, "cursorItem")) {
                m->cursorItem[0] = inum();
            } else {
                throw ParseError("unknown menu keyword '" + s + "'", k);
            }
        }
        if (!m->window.name || !*m->window.name) throw ParseError("menuDef without a name", start);
        // items: rect = rectClient offset by the menu's position (inside its border); the menu's
        // alignment when the item has none of its own
        const float inset = m->window.border ? m->window.borderSize : 0.0f;
        for (itemDef_s* it : items) {
            it->window.rect = it->window.rectClient;
            it->window.rect.x += m->window.rect.x + inset;
            it->window.rect.y += m->window.rect.y + inset;
            if (!it->window.rectClient.horzAlign && !it->window.rectClient.vertAlign) {
                it->window.rect.horzAlign = m->window.rect.horzAlign;
                it->window.rect.vertAlign = m->window.rect.vertAlign;
            }
        }
        m->itemCount = static_cast<int>(items.size());
        m->items = a_.make<itemDef_s*>(items.size());
        std::copy(items.begin(), items.end(), m->items);
        sd_->staticDvarList.numStaticDvars = static_cast<int>(staticDvars_.size());
        sd_->staticDvarList.staticDvars = a_.make<iw4::StaticDvar*>(staticDvars_.size());
        for (size_t i = 0; i < staticDvars_.size(); i++) {
            iw4::StaticDvar* d = a_.make<iw4::StaticDvar>();
            d->dvarName = const_cast<char*>(a_.str(staticDvars_[i]));
            sd_->staticDvarList.staticDvars[i] = d;
        }
        m->expressionData = sd_;
        for (const std::string& n : materials_) f_.materials.push_back(n);
        materials_.clear();
        menu_ = nullptr;
        return m;
    }

    // ---- items ----
    iw4::editFieldDef_s* editField(itemDef_s* it, const Tok& k) {
        if (!it->typeData.data || !isEditType(it->type))
            throw ParseError("'" + k.s + "' needs an edit-field item type first (type ITEM_TYPE_EDITFIELD, ITEM_TYPE_SLIDER, ...)", k);
        return it->typeData.editField;
    }
    iw4::listBoxDef_s* listBox(itemDef_s* it, const Tok& k) {
        if (it->type != 6 || !it->typeData.data) throw ParseError("'" + k.s + "' needs type ITEM_TYPE_LISTBOX first", k);
        return it->typeData.listBox;
    }
    iw4::multiDef_s* multi(itemDef_s* it, const Tok& k) {
        if (it->type != 12 || !it->typeData.data) throw ParseError("'" + k.s + "' needs type ITEM_TYPE_MULTI first", k);
        return it->typeData.multi;
    }
    void setType(itemDef_s* it, int type) {
        it->type = type;
        it->dataType = type;
        if (it->typeData.data) return;
        if (type == 6) it->typeData.listBox = a_.make<iw4::listBoxDef_s>();
        else if (isEditType(type)) it->typeData.editField = a_.make<iw4::editFieldDef_s>();
        else if (type == 12) it->typeData.multi = a_.make<iw4::multiDef_s>();
        else if (type == 20) it->typeData.ticker = a_.make<iw4::newsTickerDef_s>();
        else if (type == 21) it->typeData.scroll = a_.make<iw4::textScrollDef_s>();
    }
    void floatExpression(int target, std::vector<iw4::ItemFloatExpression>& list) {
        iw4::ItemFloatExpression e{};
        e.target = target;
        e.expression = parenExpr();
        list.push_back(e);
    }
    itemDef_s* parseItem() {
        itemDef_s* it = a_.make<itemDef_s>();
        initItem(*it);
        std::vector<iw4::ItemFloatExpression> fexp;
        expect("{");
        for (;;) {
            const Tok& k = next();
            if (isPunct(k, "}")) break;
            if (k.type != Tok::Name) throw ParseError("expected an item keyword, got '" + k.s + "'", k);
            const std::string& s = k.s;
            if (windowKeyword(it->window, k)) {
            } else if (ieq(s, "rect")) rect(it->window.rectClient);
            else if (ieq(s, "type")) setType(it, inum());
            else if (ieq(s, "ownerdraw")) it->window.ownerDraw = inum(), it->type = 8;
            else if (ieq(s, "align")) it->alignment = inum();
            else if (ieq(s, "textfont")) it->fontEnum = inum();
            else if (ieq(s, "textalign")) it->textAlignMode = inum();
            else if (ieq(s, "textalignx")) it->textalignx = fnum();
            else if (ieq(s, "textaligny")) it->textaligny = fnum();
            else if (ieq(s, "textscale")) it->textscale = fnum();
            else if (ieq(s, "textstyle")) it->textStyle = inum();
            else if (ieq(s, "gamemsgwindowindex")) it->gameMsgWindowIndex = inum();
            else if (ieq(s, "gamemsgwindowmode")) it->gameMsgWindowMode = inum();
            else if (ieq(s, "text")) it->text = cstr();
            else if (ieq(s, "itemFlags")) it->itemFlags = inum();
            else if (ieq(s, "mouseEnterText")) it->mouseEnterText = handlerSet();
            else if (ieq(s, "mouseExitText")) it->mouseExitText = handlerSet();
            else if (ieq(s, "mouseEnter")) it->mouseEnter = handlerSet();
            else if (ieq(s, "mouseExit")) it->mouseExit = handlerSet();
            else if (ieq(s, "action")) it->action = handlerSet();
            else if (ieq(s, "accept")) it->accept = handlerSet();
            else if (ieq(s, "onFocus")) it->onFocus = handlerSet();
            else if (ieq(s, "leaveFocus")) it->leaveFocus = handlerSet();
            else if (ieq(s, "dvar")) {
                it->dvar = cstr();
                if (it->typeData.data && isEditType(it->type)) {
                    iw4::editFieldDef_s* e = it->typeData.editField;
                    e->minVal = e->maxVal = e->defVal = -1;
                }
            } else if (ieq(s, "dvarFloat")) {
                it->dvar = cstr();
                iw4::editFieldDef_s* e = editField(it, k);
                e->defVal = fnum(), e->minVal = fnum(), e->maxVal = fnum();
            } else if (ieq(s, "editFieldRange")) {  // default min max without a dvar
                iw4::editFieldDef_s* e = editField(it, k);
                e->defVal = fnum(), e->minVal = fnum(), e->maxVal = fnum();
            } else if (ieq(s, "dvarTest")) it->dvarTest = cstr();
            else if (ieq(s, "localvar")) it->localVar = cstr();
            else if (ieq(s, "execKey")) keyHandler(it->onKey, keyArg());
            else if (ieq(s, "execKeyInt")) keyHandler(it->onKey, inum());
            else if (ieq(s, "focusSound")) {
                it->focusSound = a_.make<iw4::snd_alias_list_t>();
                it->focusSound->aliasName = cstr();
            } else if (ieq(s, "special")) it->special = fnum();
            else if (ieq(s, "feeder")) it->special = fnum();
            else if (ieq(s, "imageTrack")) it->imageTrack = inum();
            else if (ieq(s, "glowColor")) color(it->glowColor);
            else if (ieq(s, "decodeEffect")) {
                it->decayActive = true;
                it->fxLetterTime = inum(), it->fxDecayStartTime = inum(), it->fxDecayDuration = inum();
            } else if (ieq(s, "maxChars")) editField(it, k)->maxChars = inum();
            else if (ieq(s, "maxCharsGotoNext")) editField(it, k)->maxCharsGotoNext = inum();
            else if (ieq(s, "maxPaintChars")) editField(it, k)->maxPaintChars = inum();
            else if (ieq(s, "elementWidth")) listBox(it, k)->elementWidth = fnum();
            else if (ieq(s, "elementHeight")) listBox(it, k)->elementHeight = fnum();
            else if (ieq(s, "elementType")) listBox(it, k)->elementStyle = inum();
            else if (ieq(s, "drawPadding")) listBox(it, k)->drawPadding = inum();
            else if (ieq(s, "notselectable")) listBox(it, k)->notselectable = 1;
            else if (ieq(s, "noScrollBars")) listBox(it, k)->noScrollBars = 1;
            else if (ieq(s, "usePaging")) listBox(it, k)->usePaging = 1;
            else if (ieq(s, "selectBorder")) color(listBox(it, k)->selectBorder);
            else if (ieq(s, "selectIcon")) listBox(it, k)->selectIcon = material(str());
            else if (ieq(s, "doubleClick")) listBox(it, k)->onDoubleClick = handlerSet();
            else if (ieq(s, "columns")) {
                iw4::listBoxDef_s* lb = listBox(it, k);
                const int n = inum();
                if (n < 0 || n > 16) throw ParseError("columns: at most 16", k);
                lb->numColumns = n;
                for (int c = 0; c < n; c++) {
                    lb->columnInfo[c].pos = inum();
                    lb->columnInfo[c].width = inum();
                    lb->columnInfo[c].maxChars = inum();
                    lb->columnInfo[c].alignment = inum();
                }
            } else if (ieq(s, "dvarStrList") || ieq(s, "dvarFloatList")) {
                iw4::multiDef_s* md = multi(it, k);
                const bool strs = ieq(s, "dvarStrList");
                md->strDef = strs ? 1 : 0;
                md->count = 0;
                expect("{");
                while (!isPunct(peek(), "}")) {
                    if (md->count >= 32) throw ParseError("at most 32 choices", k);
                    md->dvarList[md->count] = cstr();
                    if (isPunct(peek(), ";") || isPunct(peek(), ",")) next();
                    if (strs) md->dvarStr[md->count] = cstr();
                    else md->dvarValue[md->count] = fnum();
                    if (isPunct(peek(), ";") || isPunct(peek(), ",")) next();
                    md->count++;
                }
                next();
            } else if (ieq(s, "dvarEnumList")) {
                if (it->type != 13) throw ParseError("dvarEnumList needs type ITEM_TYPE_DVARENUM first", k);
                it->typeData.enumDvarName = cstr();
            } else if (ieq(s, "newsFeed") || ieq(s, "speed") || ieq(s, "spacing")) {
                if (it->type != 20 || !it->typeData.data) throw ParseError("'" + s + "' needs type ITEM_TYPE_NEWS_TICKER first", k);
                int& f = ieq(s, "newsFeed") ? it->typeData.ticker->feedId : ieq(s, "speed") ? it->typeData.ticker->speed : it->typeData.ticker->spacing;
                f = inum();
            } else if (ieq(s, "visible")) {
                if (isKeyword(peek(), "when")) next(), it->visibleExp = parenExpr();
                else if (inum()) it->window.dynamicFlags[0] |= kDynVisible;
                else it->window.dynamicFlags[0] &= ~kDynVisible;
            } else if (ieq(s, "disabled")) {
                if (!isKeyword(peek(), "when")) throw ParseError("expected 'disabled when ( ... )'", k);
                next();
                it->disabledExp = parenExpr();
            } else if (ieq(s, "exp")) {
                const Tok& what = next();
                if (ieq(what.s, "text")) it->textExp = parenExpr();
                else if (ieq(what.s, "material")) it->materialExp = parenExpr();
                else if (ieq(what.s, "disabled")) it->disabledExp = parenExpr();
                else if (ieq(what.s, "rect") || ieq(what.s, "forecolor") || ieq(what.s, "glowcolor") || ieq(what.s, "backcolor")) {
                    const std::string comp = str();
                    int target = -1;
                    for (int i = 0; i < 19; i++) {
                        std::string n = kFloatTargets[i];
                        const size_t sp = n.find(' ');
                        if (ieq(n.substr(0, sp), what.s.c_str()) && ieq(n.substr(sp + 1), comp.c_str())) target = i;
                    }
                    if (target < 0) throw ParseError("unknown target 'exp " + what.s + " " + comp + "'", what);
                    floatExpression(target, fexp);
                } else {
                    throw ParseError("unknown item expression 'exp " + what.s + "'", what);
                }
            } else {
                bool done = false;
                for (int b = 0; b < 5; b++)
                    if (ieq(s, kDvarFlagKeys[b])) {
                        it->dvarFlags |= 1 << b;
                        it->enableDvar = scriptString();
                        done = true;
                    }
                if (!done) throw ParseError("unknown item keyword '" + s + "'", k);
            }
        }
        it->floatExpressionCount = static_cast<int>(fexp.size());
        if (!fexp.empty()) {
            it->floatExpressions = a_.make<iw4::ItemFloatExpression>(fexp.size());
            std::copy(fexp.begin(), fexp.end(), it->floatExpressions);
        }
        return it;
    }
};

// ---- decompiler ----
std::string fmtFloat(float v) {
    char b[64];
    for (int prec = 6; prec <= 9; prec++) {
        std::snprintf(b, sizeof b, "%.*g", prec, v);
        if (static_cast<float>(std::strtod(b, nullptr)) == v) break;
    }
    return b;
}
std::string fmtExprFloat(float v) {  // keeps a '.' so it parses back as a float
    std::string s = fmtFloat(v);
    if (s.find_first_of(".eEn") == std::string::npos) s += ".0";
    return s;
}
std::string quote(const char* s) {
    std::string o = "\"";
    for (const char* p = s ? s : ""; *p; p++) {
        if (*p == '"' || *p == '\\') o += '\\';
        if (*p == '\n') {
            o += "\\n";
            continue;
        }
        o += *p;
    }
    return o + "\"";
}
bool isPlainName(const std::string& s) {
    if (s.empty() || !(std::isalpha(static_cast<unsigned char>(s[0])) || s[0] == '_')) return false;
    for (char c : s)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') return false;
    return true;
}

class Writer {
public:
    explicit Writer(bool verbose, int indent = 0) : verbose_(verbose), indent_(indent) {}
    std::string out;

    void menu(const menuDef_t& m) {
        menu_ = &m;
        line("menuDef");
        open();
        window(m.window, false);
        kvs("font", m.font);
        if (m.fullScreen) kvi("fullscreen", m.fullScreen);
        if (m.fadeCycle != 1) kvi("fadeCycle", m.fadeCycle);
        if (m.fadeClamp != 1.0f) kvf("fadeClamp", m.fadeClamp);
        if (m.fadeAmount != 0.1f) kvf("fadeAmount", m.fadeAmount);
        if (m.fadeInAmount != 0) kvf("fadeInAmount", m.fadeInAmount);
        if (m.blurRadius != 0) kvf("blurWorld", m.blurRadius);
        kvs("allowedBinding", m.allowedBinding);
        kvs("soundloop", m.soundName);
        if (m.imageTrack) kvi("imageTrack", m.imageTrack);
        if (m.cursorItem[0] != -1) kvi("cursorItem", m.cursorItem[0]);
        colorKv("focuscolor", m.focusColor, false);
        if (m.visibleExp) line("visible when " + expr(m.visibleExp, true));
        const char* const rx[] = {"X", "Y", "W", "H"};
        const Statement_s* re[] = {m.rectXExp, m.rectYExp, m.rectWExp, m.rectHExp};
        for (int i = 0; i < 4; i++)
            if (re[i]) line(std::string("exp rect ") + rx[i] + " " + expr(re[i], true));
        if (m.openSoundExp) line("exp openSound " + expr(m.openSoundExp, true));
        if (m.closeSoundExp) line("exp closeSound " + expr(m.closeSoundExp, true));
        handlers("onOpen", m.onOpen);
        handlers("onRequestClose", m.onCloseRequest);
        handlers("onClose", m.onClose);
        handlers("onESC", m.onESC);
        keys(m.onKey);
        for (int i = 0; i < m.itemCount; i++)
            if (m.items && m.items[i]) item(*m.items[i]);
        close();
        menu_ = nullptr;
    }

private:
    bool verbose_;
    int indent_;
    const menuDef_t* menu_ = nullptr;

    void line(const std::string& s) { out += std::string(indent_, '\t') + s + "\n"; }
    void open() { line("{"), indent_++; }
    void close() { indent_--, line("}"); }
    void kvs(const char* k, const char* v) {
        if (v) line(std::string(k) + " " + quote(v));
    }
    void kvi(const char* k, int v) { line(std::string(k) + " " + std::to_string(v)); }
    void kvf(const char* k, float v) { line(std::string(k) + " " + fmtFloat(v)); }
    void colorKv(const char* k, const float* c, bool always, float def = 0) {
        if (!always && c[0] == def && c[1] == def && c[2] == def && c[3] == def) return;
        line(std::string(k) + " " + fmtFloat(c[0]) + " " + fmtFloat(c[1]) + " " + fmtFloat(c[2]) + " " + fmtFloat(c[3]));
    }
    static std::string rectText(const iw4::rectDef_s& r) {
        std::string s = fmtFloat(r.x) + " " + fmtFloat(r.y) + " " + fmtFloat(r.w) + " " + fmtFloat(r.h);
        if (r.horzAlign || r.vertAlign) s += " " + std::to_string(int(r.horzAlign)) + " " + std::to_string(int(r.vertAlign));
        return s;
    }
    static std::string materialName(const iw4::Material* m) {
        const char* n = m && m->info.name ? m->info.name : "";
        return n[0] == ',' ? n + 1 : n;
    }
    void window(const windowDef_t& w, bool isItem) {
        kvs("name", w.name);
        const iw4::rectDef_s& r = isItem ? w.rectClient : w.rect;
        line("rect " + rectText(r));
        if (verbose_ && isItem) line("// screen rect " + rectText(w.rect));
        if (verbose_ && !isItem) line("// client rect " + rectText(w.rectClient));
        kvs("group", w.group);
        if (w.style) kvi("style", w.style);
        if (w.border) kvi("border", w.border);
        if (w.borderSize != 0) kvf("borderSize", w.borderSize);
        if (w.ownerDraw && !isItem) kvi("ownerdraw", w.ownerDraw);
        if (w.ownerDrawFlags) kvi("ownerdrawFlag", w.ownerDrawFlags);
        const uint32_t sf = static_cast<uint32_t>(w.staticFlags);
        for (size_t i = 0; i < std::size(kStaticFlagBits); i++)
            if (sf & kStaticFlagBits[i]) line(kStaticFlagNames[i]);
        if (sf & ~kKnownStatic) line("staticFlags " + std::to_string(w.staticFlags));
        const int df = w.dynamicFlags[0];
        if (df & kDynVisible) line("visible 1");
        const bool fcDefault = w.foreColor[0] == 1 && w.foreColor[1] == 1 && w.foreColor[2] == 1 && w.foreColor[3] == 1;
        if ((df & kDynForecolor) || !fcDefault) colorKv("forecolor", w.foreColor, true);
        if ((df & ~(kDynVisible | kDynForecolor)) || (!fcDefault && !(df & kDynForecolor))) line("dynamicFlags " + std::to_string(df));
        colorKv("backcolor", w.backColor, false);
        colorKv("bordercolor", w.borderColor, false);
        colorKv("outlinecolor", w.outlineColor, false);
        colorKv("disablecolor", w.disableColor, false);
        if (w.background) line("background " + quote(materialName(w.background).c_str()));
    }
    void item(const itemDef_s& it) {
        line("itemDef");
        open();
        // the type first: it allocates the type data the keywords below fill
        const bool td = it.typeData.data && hasTypeData(it.type);
        if (it.type == 8) {
            if (it.dataType) kvi("type", it.dataType);
        } else if (it.type || td) {
            kvi("type", it.type);
        }
        window(it.window, true);
        if (it.type == 8 || it.window.ownerDraw) kvi("ownerdraw", it.window.ownerDraw);
        if (it.type != 8 && it.dataType != it.type) line("// note: data type " + std::to_string(it.dataType) + " differs from the type");
        kvs("text", it.text);
        if (it.alignment) kvi("align", it.alignment);
        if (it.fontEnum) kvi("textfont", it.fontEnum);
        if (it.textAlignMode) kvi("textalign", it.textAlignMode);
        if (it.textalignx != 0) kvf("textalignx", it.textalignx);
        if (it.textaligny != 0) kvf("textaligny", it.textaligny);
        if (it.textscale != 0.55f) kvf("textscale", it.textscale);
        if (it.textStyle) kvi("textstyle", it.textStyle);
        if (it.gameMsgWindowIndex) kvi("gamemsgwindowindex", it.gameMsgWindowIndex);
        if (it.gameMsgWindowMode) kvi("gamemsgwindowmode", it.gameMsgWindowMode);
        if (it.itemFlags) kvi("itemFlags", it.itemFlags);
        if (it.special != 0) kvf(it.type == 6 ? "feeder" : "special", it.special);
        if (it.imageTrack) kvi("imageTrack", it.imageTrack);
        colorKv("glowColor", it.glowColor, false);
        if (it.decayActive)
            line("decodeEffect " + std::to_string(it.fxLetterTime) + " " + std::to_string(it.fxDecayStartTime) + " " + std::to_string(it.fxDecayDuration));
        if (it.focusSound) kvs("focusSound", it.focusSound->aliasName && it.focusSound->aliasName[0] == ',' ? it.focusSound->aliasName + 1 : it.focusSound->aliasName);
        kvs("localvar", it.localVar);
        kvs("dvarTest", it.dvarTest);
        // dvar + type data
        const iw4::editFieldDef_s* ef = td && isEditType(it.type) ? it.typeData.editField : nullptr;
        if (it.dvar) {
            if (ef && !(ef->minVal == -1 && ef->maxVal == -1 && ef->defVal == -1))
                line("dvarFloat " + quote(it.dvar) + " " + fmtFloat(ef->defVal) + " " + fmtFloat(ef->minVal) + " " + fmtFloat(ef->maxVal));
            else
                kvs("dvar", it.dvar);
        } else if (ef && (ef->minVal != 0 || ef->maxVal != 0 || ef->defVal != 0)) {
            line("editFieldRange " + fmtFloat(ef->defVal) + " " + fmtFloat(ef->minVal) + " " + fmtFloat(ef->maxVal));
        }
        if (ef) {
            if (ef->maxChars) kvi("maxChars", ef->maxChars);
            if (ef->maxCharsGotoNext) kvi("maxCharsGotoNext", ef->maxCharsGotoNext);
            if (ef->maxPaintChars) kvi("maxPaintChars", ef->maxPaintChars);
        }
        if (td && it.type == 6) {
            const iw4::listBoxDef_s& lb = *it.typeData.listBox;
            if (lb.elementWidth != 0) kvf("elementWidth", lb.elementWidth);
            if (lb.elementHeight != 0) kvf("elementHeight", lb.elementHeight);
            if (lb.elementStyle) kvi("elementType", lb.elementStyle);
            if (lb.drawPadding) kvi("drawPadding", lb.drawPadding);
            if (lb.notselectable) line("notselectable");
            if (lb.noScrollBars) line("noScrollBars");
            if (lb.usePaging) line("usePaging");
            colorKv("selectBorder", lb.selectBorder, false);
            if (lb.selectIcon) line("selectIcon " + quote(materialName(lb.selectIcon).c_str()));
            if (lb.numColumns) {
                std::string c = "columns " + std::to_string(lb.numColumns);
                for (int i = 0; i < lb.numColumns && i < 16; i++)
                    c += "  " + std::to_string(lb.columnInfo[i].pos) + " " + std::to_string(lb.columnInfo[i].width) + " " + std::to_string(lb.columnInfo[i].maxChars) +
                         " " + std::to_string(lb.columnInfo[i].alignment);
                line(c);
            }
            handlers("doubleClick", lb.onDoubleClick);
        }
        if (td && it.type == 12) {
            const iw4::multiDef_s& md = *it.typeData.multi;
            std::string c = md.strDef ? "dvarStrList {" : "dvarFloatList {";
            for (int i = 0; i < md.count && i < 32; i++) {
                c += " " + quote(md.dvarList[i]) + " ";
                c += md.strDef ? quote(md.dvarStr[i]) : fmtFloat(md.dvarValue[i]);
            }
            line(c + " }");
        }
        if (td && it.type == 13) kvs("dvarEnumList", it.typeData.enumDvarName);
        if (td && it.type == 20) {
            const iw4::newsTickerDef_s& t = *it.typeData.ticker;
            if (t.feedId) kvi("newsFeed", t.feedId);
            if (t.speed) kvi("speed", t.speed);
            if (t.spacing) kvi("spacing", t.spacing);
        }
        for (int b = 0; b < 5; b++)
            if (it.dvarFlags & (1 << b)) line(std::string(kDvarFlagKeys[b]) + " { " + scriptText(it.enableDvar) + "}");
        if (it.visibleExp) line("visible when " + expr(it.visibleExp, true));
        if (it.disabledExp) line("disabled when " + expr(it.disabledExp, true));
        if (it.textExp) line("exp text " + expr(it.textExp, true));
        if (it.materialExp) line("exp material " + expr(it.materialExp, true));
        for (int i = 0; i < it.floatExpressionCount; i++) {
            const iw4::ItemFloatExpression& f = it.floatExpressions[i];
            const std::string target = f.target >= 0 && f.target < 19 ? kFloatTargets[f.target] : "rect X";
            line("exp " + target + " " + expr(f.expression, true));
        }
        handlers("mouseEnterText", it.mouseEnterText);
        handlers("mouseExitText", it.mouseExitText);
        handlers("mouseEnter", it.mouseEnter);
        handlers("mouseExit", it.mouseExit);
        handlers("onFocus", it.onFocus);
        handlers("leaveFocus", it.leaveFocus);
        handlers("action", it.action);
        handlers("accept", it.accept);
        keys(it.onKey);
        close();
    }
    void keys(const iw4::ItemKeyHandler* k) {
        for (; k; k = k->next) {
            const int c = k->key;
            if (c > 32 && c < 127 && c != '"' && c != '\\') line(std::string("execKey \"") + char(c) + "\"");
            else kvi("execKeyInt", c);
            set(k->action);
        }
    }
    void handlers(const char* name, const MenuEventHandlerSet* s) {
        if (!s) return;
        line(name);
        set(s);
    }
    // A stored script back to source: re-read its tokens (quoting decides nothing on the way
    // back in: anything longer than one character is stored quoted).
    static std::string scriptText(const char* script) {
        std::vector<Tok> toks;
        lex(script ? script : "", 0, toks);
        std::string o;
        for (const Tok& t : toks) {
            const bool bare = (t.type == Tok::Name && !ieq(t.s, "if") && !ieq(t.s, "else") && lower(t.s).rfind("setlocalvar", 0) != 0) ||
                              t.type == Tok::Number || (t.type == Tok::Punct && t.s == ";");
            o += (bare ? t.s : quote(t.s.c_str())) + (t.s == ";" ? " " : " ");
        }
        return o;
    }
    void set(const MenuEventHandlerSet* s) {
        open();
        std::string pending;  // adjacent unconditional handlers run as one script
        auto flush = [&] {
            if (!pending.empty()) line(scriptText(pending.c_str()));
            pending.clear();
        };
        for (int i = 0; s && i < s->eventHandlerCount; i++) {
            const MenuEventHandler* h = s->eventHandlers[i];
            if (!h) continue;
            switch (h->eventType) {
                case 0: pending += h->eventData.unconditionalScript ? h->eventData.unconditionalScript : ""; break;
                case 1:
                    flush();
                    line("if " + expr(h->eventData.conditionalScript->eventExpression, true));
                    set(h->eventData.conditionalScript->eventHandlerSet);
                    break;
                case 2:
                    flush();
                    line("else");
                    set(h->eventData.elseScript);
                    break;
                default: {
                    flush();
                    static const char* const k[] = {"setLocalVarBool", "setLocalVarInt", "setLocalVarFloat", "setLocalVarString"};
                    const iw4::SetLocalVarData* d = h->eventData.setLocalVarData;
                    const std::string n = d->localVarName ? d->localVarName : "";
                    line(std::string(k[h->eventType - 3]) + " " + (isPlainName(n) ? n : quote(n.c_str())) + " " + expr(d->expression, false) + ";");
                }
            }
        }
        flush();
        close();
    }
    // Expression text. paren: it is a "( ... )" one (the stored list misses its last ')').
    std::string expr(const Statement_s* s, bool paren) {
        int depth = 0;
        std::string o = entries(s, depth, s ? s->supportingData : nullptr);
        // "( ..." whose first '(' stays open to the end: written back as "( ... )"
        bool wrapped = s && s->numEntries && s->entries[0].type == 0 && s->entries[0].data.op == OP_LPAREN && depth == 1;
        for (int i = 0, d = 0; wrapped && i < s->numEntries; i++) {
            const iw4::expressionEntry& e = s->entries[i];
            if (e.type == 0) d += e.data.op == OP_LPAREN || e.data.op >= OP_FUNC_FIRST ? 1 : e.data.op == OP_RPAREN ? -1 : 0;
            if (i > 0 && d <= 0) wrapped = false;
        }
        if (paren && wrapped) return o + " )";
        // stored as written: end it with ';' so the next line can't run into it (also closes
        // what a function op left open, as in "getfocuseditemy(" for a setLocalVar)
        return o + (paren ? " ;" : "");
    }
    std::string entries(const Statement_s* s, int& depth, const iw4::ExpressionSupportingData* sd) {
        if (!s) return "";
        if (s->supportingData) sd = s->supportingData;
        if (!sd && menu_) sd = menu_->expressionData;
        std::string o;
        auto add = [&](const std::string& t) {
            if (!o.empty()) o += " ";
            o += t;
        };
        for (int i = 0; i < s->numEntries; i++) {
            const iw4::expressionEntry& e = s->entries[i];
            if (e.type == 0) {
                const int op = e.data.op;
                if (op >= OP_STATIC_FIRST && op < OP_STATIC_FIRST + 4) {
                    static const char* const n[] = {"dvarint", "dvarbool", "dvarfloat", "dvarstring"};
                    std::string name = "?";
                    if (i + 1 < s->numEntries && s->entries[i + 1].type != 0) {
                        const int idx = s->entries[i + 1].data.operand.internals.intVal;
                        if (sd && idx >= 0 && idx < sd->staticDvarList.numStaticDvars && sd->staticDvarList.staticDvars[idx])
                            name = sd->staticDvarList.staticDvars[idx]->dvarName ? sd->staticDvarList.staticDvars[idx]->dvarName : "";
                        i++;
                    }
                    add(std::string(n[op - OP_STATIC_FIRST]) + "( " + quote(name.c_str()));
                    depth++;
                } else if (op >= OP_FUNC_FIRST && op < kOpCount) {
                    add(std::string(kOps[op]) + "(");
                    depth++;
                } else if (op > 0 && op < kOpCount) {
                    add(kOps[op]);
                    if (op == OP_LPAREN) depth++;
                    if (op == OP_RPAREN) depth--;
                } else {
                    add("/*op " + std::to_string(op) + "*/");
                }
                continue;
            }
            const iw4::Operand& p = e.data.operand;
            if (p.dataType == iw4::VAL_INT) add(std::to_string(p.internals.intVal));
            else if (p.dataType == iw4::VAL_FLOAT) add(fmtExprFloat(p.internals.floatVal));
            else if (p.dataType == iw4::VAL_STRING) add(quote(p.internals.stringVal.string));
            else {  // a shared sub-statement: inline it in parentheses
                int d = 0;
                std::string inner = entries(p.internals.function, d, sd);
                for (; d > 0; d--) inner += " )";
                add(inner);
            }
        }
        return o;
    }
};

// ---- zone writer (mirrors zonesim menuAt) ----
class ZoneOut {
public:
    ZoneOut(zone::ZoneWriter& w, const MaterialRefFn& mat) : w_(w), mat_(mat) {}

    void menu(const menuDef_t& m) {
        menuDef_t s = m;
        windowFields(s.window);
        follow(s.font);
        s.fontIndex = 0;
        follow(s.onOpen), follow(s.onCloseRequest), follow(s.onClose), follow(s.onESC), follow(s.onKey), follow(s.visibleExp);
        follow(s.allowedBinding), follow(s.soundName);
        follow(s.rectXExp), follow(s.rectYExp), follow(s.rectWExp), follow(s.rectHExp), follow(s.openSoundExp), follow(s.closeSoundExp);
        s.itemCount = m.items ? m.itemCount : 0;
        if (s.items && s.itemCount) follow(s.items);
        else s.items = nullptr;
        std::memset(s.scaleTransition, 0, sizeof(iw4::menuTransition) * 4);
        follow(s.expressionData);
        w_.writeStruct(s);
        w_.push(zone::BLOCK_VIRTUAL);
        sdRef_ = 0;
        if (m.expressionData) {
            w_.align(zone::kAlign4);
            sdRef_ = w_.here();
            supportingData(*m.expressionData);
        }
        sd_ = m.expressionData;
        window(m.window);
        str(m.font);
        handlerSet(m.onOpen);
        handlerSet(m.onClose);
        handlerSet(m.onCloseRequest);
        handlerSet(m.onESC);
        keyHandlers(m.onKey);
        statement(m.visibleExp);
        str(m.allowedBinding);
        str(m.soundName);
        for (const Statement_s* e : {m.rectXExp, m.rectYExp, m.rectWExp, m.rectHExp, m.openSoundExp, m.closeSoundExp}) statement(e);
        if (s.items) {
            w_.align(zone::kAlign4);
            for (int i = 0; i < s.itemCount; i++) w_.u64(m.items[i] ? zone::kPtrFollow : 0);
            for (int i = 0; i < s.itemCount; i++)
                if (m.items[i]) item(*m.items[i]);
        }
        w_.pop();
    }

private:
    zone::ZoneWriter& w_;
    const MaterialRefFn& mat_;
    uint64_t sdRef_ = 0;
    const iw4::ExpressionSupportingData* sd_ = nullptr;

    template <class T>
    static void follow(T*& p) {
        if (p) p = reinterpret_cast<T*>(static_cast<uintptr_t>(zone::kPtrFollow));
    }
    template <class T>
    static T* F() {
        return reinterpret_cast<T*>(static_cast<uintptr_t>(zone::kPtrFollow));
    }
    static void windowFields(windowDef_t& w) {
        follow(w.name);
        follow(w.group);
        if (w.background) w.background = reinterpret_cast<iw4::Material*>(static_cast<uintptr_t>(zone::kPtrInsert));
        w.nextTime = 0;
    }
    void str(const char* s) {
        if (s) w_.xstring(s);
    }
    void window(const windowDef_t& w) {
        str(w.name);
        str(w.group);
        if (w.background) mat_(w_, w.background->info.name ? (w.background->info.name[0] == ',' ? w.background->info.name + 1 : w.background->info.name) : "");
    }
    void supportingData(const iw4::ExpressionSupportingData& d) {
        iw4::ExpressionSupportingData s{};
        s.staticDvarList.numStaticDvars = d.staticDvarList.numStaticDvars;
        if (s.staticDvarList.numStaticDvars) s.staticDvarList.staticDvars = F<iw4::StaticDvar*>();
        s.uiStrings.totalStrings = 0;
        s.uifunctions.totalFunctions = 0;
        w_.writeStruct(s);
        if (s.staticDvarList.numStaticDvars) {
            w_.align(zone::kAlign4);
            for (int i = 0; i < d.staticDvarList.numStaticDvars; i++) w_.u64(zone::kPtrFollow);
            for (int i = 0; i < d.staticDvarList.numStaticDvars; i++) {
                w_.align(zone::kAlign4);
                w_.u64(0);
                w_.u64(zone::kPtrFollow);
                const iw4::StaticDvar* v = d.staticDvarList.staticDvars[i];
                w_.xstring(v && v->dvarName ? v->dvarName : "");
            }
        }
    }
    // Flattens shared sub-statements (operand type 3) into parenthesised entries: the game
    // evaluates them the same way, and the writer then needs only the menu's own data.
    void flatten(const Statement_s* s, std::vector<iw4::expressionEntry>& out, bool& usesStatic) {
        for (int i = 0; i < s->numEntries; i++) {
            const iw4::expressionEntry& e = s->entries[i];
            if (e.type == 0 && e.data.op >= OP_STATIC_FIRST && e.data.op < OP_STATIC_FIRST + 4) usesStatic = true;
            if (e.type != 0 && e.data.operand.dataType == iw4::VAL_FUNCTION) {
                const size_t before = out.size();
                if (e.data.operand.internals.function) flatten(e.data.operand.internals.function, out, usesStatic);
                int depth = 0;
                for (size_t k = before; k < out.size(); k++)
                    if (out[k].type == 0) depth += out[k].data.op == OP_LPAREN || out[k].data.op >= OP_FUNC_FIRST ? 1 : out[k].data.op == OP_RPAREN ? -1 : 0;
                for (; depth > 0; depth--) {
                    iw4::expressionEntry r{};
                    r.data.op = static_cast<iw4::operationEnum>(OP_RPAREN);
                    out.push_back(r);
                }
                continue;
            }
            out.push_back(e);
        }
    }
    void statementAt(const Statement_s* st) {  // the field held -1
        std::vector<iw4::expressionEntry> e;
        bool usesStatic = false;
        flatten(st, e, usesStatic);
        Statement_s s{};
        s.numEntries = static_cast<int>(e.size());
        if (!e.empty()) s.entries = F<iw4::expressionEntry>();
        s.supportingData = usesStatic && sdRef_ ? reinterpret_cast<iw4::ExpressionSupportingData*>(static_cast<uintptr_t>(sdRef_)) : nullptr;
        w_.align(zone::kAlign4);
        w_.writeStruct(s);
        if (e.empty()) return;
        std::vector<iw4::expressionEntry> disk = e;
        for (iw4::expressionEntry& x : disk) {
            if (x.type == 0) {
                const int op = x.data.op;
                std::memset(&x.data, 0, sizeof x.data);
                x.data.op = static_cast<iw4::operationEnum>(op);
            } else if (x.data.operand.dataType == iw4::VAL_STRING) {
                if (x.data.operand.internals.stringVal.string) follow(x.data.operand.internals.stringVal.string);
            }
        }
        w_.align(zone::kAlign4);
        for (const iw4::expressionEntry& x : disk) w_.writeStruct(x);
        for (const iw4::expressionEntry& x : e)
            if (x.type != 0 && x.data.operand.dataType == iw4::VAL_STRING) str(x.data.operand.internals.stringVal.string);
    }
    void statement(const Statement_s* st) {
        if (st) statementAt(st);
    }
    void handlerSet(const MenuEventHandlerSet* hs) {
        if (!hs) return;
        w_.align(zone::kAlign4);
        MenuEventHandlerSet s{};
        s.eventHandlerCount = hs->eventHandlerCount;
        if (hs->eventHandlers && hs->eventHandlerCount) s.eventHandlers = F<MenuEventHandler*>();
        w_.writeStruct(s);
        if (!s.eventHandlers) return;
        w_.align(zone::kAlign4);
        for (int i = 0; i < hs->eventHandlerCount; i++) w_.u64(hs->eventHandlers[i] ? zone::kPtrFollow : 0);
        for (int i = 0; i < hs->eventHandlerCount; i++) {
            const MenuEventHandler* h = hs->eventHandlers[i];
            if (!h) continue;
            w_.align(zone::kAlign4);
            MenuEventHandler d{};
            d.eventType = h->eventType;
            const bool has = h->eventData.unconditionalScript != nullptr;
            if (has) d.eventData.unconditionalScript = reinterpret_cast<const char*>(static_cast<uintptr_t>(zone::kPtrFollow));
            w_.writeStruct(d);
            if (!has) continue;
            switch (h->eventType) {
                case 0: w_.xstring(h->eventData.unconditionalScript); break;
                case 1: {
                    const iw4::ConditionalScript* c = h->eventData.conditionalScript;
                    iw4::ConditionalScript cd{};
                    if (c->eventHandlerSet) cd.eventHandlerSet = F<MenuEventHandlerSet>();
                    if (c->eventExpression) cd.eventExpression = F<Statement_s>();
                    w_.align(zone::kAlign4);
                    w_.writeStruct(cd);
                    statement(c->eventExpression);
                    handlerSet(c->eventHandlerSet);
                    break;
                }
                case 2: handlerSet(h->eventData.elseScript); break;
                default: {
                    const iw4::SetLocalVarData* v = h->eventData.setLocalVarData;
                    iw4::SetLocalVarData vd{};
                    if (v->localVarName) vd.localVarName = F<const char>();
                    if (v->expression) vd.expression = F<Statement_s>();
                    w_.align(zone::kAlign4);
                    w_.writeStruct(vd);
                    str(v->localVarName);
                    statement(v->expression);
                }
            }
        }
    }
    void keyHandlers(const iw4::ItemKeyHandler* k) {
        for (; k; k = k->next) {
            iw4::ItemKeyHandler d{};
            d.key = k->key;
            if (k->action) d.action = F<MenuEventHandlerSet>();
            if (k->next) d.next = F<iw4::ItemKeyHandler>();
            w_.align(zone::kAlign4);
            w_.writeStruct(d);
            handlerSet(k->action);
        }
    }
    void item(const itemDef_s& it) {
        itemDef_s s = it;
        windowFields(s.window);
        std::memset(&s.textRect, 0, sizeof s.textRect);
        follow(s.text);
        s.parent = nullptr;
        follow(s.mouseEnterText), follow(s.mouseExitText), follow(s.mouseEnter), follow(s.mouseExit);
        follow(s.action), follow(s.accept), follow(s.onFocus), follow(s.leaveFocus);
        follow(s.dvar), follow(s.dvarTest), follow(s.onKey), follow(s.enableDvar), follow(s.localVar);
        follow(s.focusSound);
        s.cursorPos[0] = 0;
        const bool td = it.typeData.data && hasTypeData(it.type);
        s.typeData.data = td ? reinterpret_cast<void*>(static_cast<uintptr_t>(zone::kPtrFollow)) : nullptr;
        s.floatExpressionCount = it.floatExpressions ? it.floatExpressionCount : 0;
        if (s.floatExpressionCount) follow(s.floatExpressions);
        else s.floatExpressions = nullptr;
        follow(s.visibleExp), follow(s.disabledExp), follow(s.textExp), follow(s.materialExp);
        s.fxBirthTime = 0;
        s.lastSoundPlayedTime = 0;
        w_.align(zone::kAlign4);
        w_.writeStruct(s);
        window(it.window);
        str(it.text);
        for (const MenuEventHandlerSet* h : {it.mouseEnterText, it.mouseExitText, it.mouseEnter, it.mouseExit, it.action, it.accept, it.onFocus, it.leaveFocus}) handlerSet(h);
        str(it.dvar);
        str(it.dvarTest);
        keyHandlers(it.onKey);
        str(it.enableDvar);
        str(it.localVar);
        if (it.focusSound) {  // a by-name sound alias list (Load_snd_alias_list_ptr)
            w_.push(zone::BLOCK_TEMP);
            w_.align(zone::kAlign4);
            w_.u64(zone::kPtrFollow);
            w_.u64(0);
            w_.u64(0);
            w_.push(zone::BLOCK_VIRTUAL);
            const char* n = it.focusSound->aliasName ? it.focusSound->aliasName : "";
            w_.xstring(n[0] == ',' ? std::string(n) : "," + std::string(n));
            w_.pop();
            w_.pop();
        }
        if (td) {
            if (it.type == 6) {
                iw4::listBoxDef_s lb = *it.typeData.listBox;
                lb.mousePos = 0, lb.startPos[0] = 0, lb.endPos[0] = 0;
                follow(lb.onDoubleClick);
                if (lb.selectIcon) lb.selectIcon = reinterpret_cast<iw4::Material*>(static_cast<uintptr_t>(zone::kPtrInsert));
                w_.align(zone::kAlign4);
                w_.writeStruct(lb);
                handlerSet(it.typeData.listBox->onDoubleClick);
                if (it.typeData.listBox->selectIcon) {
                    const char* n = it.typeData.listBox->selectIcon->info.name;
                    mat_(w_, n && n[0] == ',' ? n + 1 : (n ? n : ""));
                }
            } else if (isEditType(it.type)) {
                iw4::editFieldDef_s e = *it.typeData.editField;
                e.paintOffset = 0;
                w_.align(zone::kAlign4);
                w_.writeStruct(e);
            } else if (it.type == 12) {
                iw4::multiDef_s md = *it.typeData.multi;
                for (int k = 0; k < 32; k++) follow(md.dvarList[k]), follow(md.dvarStr[k]);
                w_.align(zone::kAlign4);
                w_.writeStruct(md);
                for (int k = 0; k < 32; k++) str(it.typeData.multi->dvarList[k]);
                for (int k = 0; k < 32; k++) str(it.typeData.multi->dvarStr[k]);
            } else if (it.type == 13) {
                str(it.typeData.enumDvarName);
            } else if (it.type == 20) {
                iw4::newsTickerDef_s t = *it.typeData.ticker;
                t.lastTime = 0, t.start = 0, t.end = 0, t.x = 0;
                w_.align(zone::kAlign4);
                w_.writeStruct(t);
            } else if (it.type == 21) {
                w_.align(zone::kAlign4);
                w_.u32(0);
            }
        }
        if (s.floatExpressionCount) {
            w_.align(zone::kAlign4);
            for (int i = 0; i < s.floatExpressionCount; i++) {
                iw4::ItemFloatExpression f{};
                f.target = it.floatExpressions[i].target;
                if (it.floatExpressions[i].expression) f.expression = F<Statement_s>();
                w_.writeStruct(f);
            }
            for (int i = 0; i < s.floatExpressionCount; i++) statement(it.floatExpressions[i].expression);
        }
        for (const Statement_s* e : {it.visibleExp, it.disabledExp, it.textExp, it.materialExp}) statement(e);
    }
};

}  // namespace

int opCount() { return kOpCount; }
const char* opName(int op) { return op >= 0 && op < kOpCount ? kOps[op] : "?"; }

bool parse(const std::string& text, const std::string& path, File& out, const IncludeFn& include) {
    auto arena = std::make_shared<Arena>();
    out.memory = arena;
    Preprocessor pre;
    pre.include = include;
    try {
        pre.run(text, path, 0);
        Parser p(pre.result, pre.files, *arena, out);
        p.parseFile();
    } catch (const ParseError& e) {
        const std::string f = e.file >= 0 && e.file < static_cast<int>(pre.files.size()) ? pre.files[e.file] : path;
        out.errors.push_back(f + ":" + std::to_string(e.line) + ": " + e.what());
        return false;
    }
    std::sort(out.materials.begin(), out.materials.end());
    out.materials.erase(std::unique(out.materials.begin(), out.materials.end()), out.materials.end());
    std::set<std::string> names;
    for (const menuDef_t* m : out.menus)
        if (!names.insert(lower(m->window.name)).second) out.warnings.push_back(path + ": two menus named " + m->window.name + " (the game opens the first)");
    return true;
}

bool parseFile(const std::string& path, File& out, const std::vector<std::string>& includeDirs) {
    namespace fs = std::filesystem;
    auto readAll = [](const fs::path& p, std::string& text) {
        std::ifstream in(p, std::ios::binary);
        if (!in) return false;
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        return true;
    };
    std::string text;
    if (!readAll(path, text)) {
        out.errors.push_back("can't read " + path);
        return false;
    }
    IncludeFn inc = [&](const std::string& name, const std::string& from, std::string& body, std::string& resolved) {
        std::vector<fs::path> tries;
        tries.push_back(fs::path(from).parent_path() / name);
        for (const std::string& d : includeDirs) tries.push_back(fs::path(d) / name);
        std::error_code ec;
        for (const fs::path& p : tries)
            if (fs::is_regular_file(p, ec) && readAll(p, body)) {
                resolved = p.generic_string();
                return true;
            }
        return false;
    };
    return parse(text, path, out, inc);
}

std::string decompile(const std::vector<const iw4::menuDef_t*>& list) {
    Writer w(false, 1);
    for (const menuDef_t* m : list)
        if (m) w.menu(*m);
    return "{\n" + w.out + "}\n";
}

void write(zone::ZoneWriter& w, const iw4::menuDef_t& m, const MaterialRefFn& materialRef) {
    ZoneOut z(w, materialRef);
    z.menu(m);
}

std::string compare(const iw4::menuDef_t& a, const iw4::menuDef_t& b) {
    Writer wa(true), wb(true);
    wa.menu(a);
    wb.menu(b);
    if (wa.out == wb.out) return "";
    std::istringstream ia(wa.out), ib(wb.out);
    std::string la, lb;
    int n = 0;
    while (true) {
        n++;
        const bool ga = static_cast<bool>(std::getline(ia, la)), gb = static_cast<bool>(std::getline(ib, lb));
        if (!ga && !gb) break;
        if (!ga) la = "<end>";
        if (!gb) lb = "<end>";
        if (la != lb) {
            auto trim = [](std::string s) {
                s.erase(0, s.find_first_not_of('\t'));
                return s;
            };
            return std::string(a.window.name ? a.window.name : "?") + " line " + std::to_string(n) + ": '" + trim(la) + "' vs '" + trim(lb) + "'";
        }
    }
    return "";
}

const char* builtinMenuDef() {
    return R"(// ui/menudef.h (iw4-modtools built-in)
#define ITEM_TYPE_TEXT 0
#define ITEM_TYPE_BUTTON 1
#define ITEM_TYPE_RADIOBUTTON 2
#define ITEM_TYPE_CHECKBOX 3
#define ITEM_TYPE_EDITFIELD 4
#define ITEM_TYPE_COMBO 5
#define ITEM_TYPE_LISTBOX 6
#define ITEM_TYPE_MODEL 7
#define ITEM_TYPE_OWNERDRAW 8
#define ITEM_TYPE_NUMERICFIELD 9
#define ITEM_TYPE_SLIDER 10
#define ITEM_TYPE_YESNO 11
#define ITEM_TYPE_MULTI 12
#define ITEM_TYPE_DVARENUM 13
#define ITEM_TYPE_BIND 14
#define ITEM_TYPE_MENUMODEL 15
#define ITEM_TYPE_VALIDFILEFIELD 16
#define ITEM_TYPE_DECIMALFIELD 17
#define ITEM_TYPE_UPREDITFIELD 18
#define ITEM_TYPE_GAME_MESSAGE_WINDOW 19
#define ITEM_TYPE_NEWS_TICKER 20
#define ITEM_TYPE_TEXT_SCROLL 21
#define ITEM_TYPE_EMAILFIELD 22
#define ITEM_TYPE_PASSWORDFIELD 23

#define ITEM_ALIGN_LEGACY_LEFT 0
#define ITEM_ALIGN_LEGACY_CENTER 1
#define ITEM_ALIGN_LEGACY_RIGHT 2
#define ITEM_ALIGN_TOP_LEFT 4
#define ITEM_ALIGN_TOP_CENTER 5
#define ITEM_ALIGN_TOP_RIGHT 6
#define ITEM_ALIGN_MIDDLE_LEFT 8
#define ITEM_ALIGN_MIDDLE_CENTER 9
#define ITEM_ALIGN_MIDDLE_RIGHT 10
#define ITEM_ALIGN_BOTTOM_LEFT 12
#define ITEM_ALIGN_BOTTOM_CENTER 13
#define ITEM_ALIGN_BOTTOM_RIGHT 14
#define ITEM_ALIGN_LEFT 0
#define ITEM_ALIGN_CENTER 1
#define ITEM_ALIGN_RIGHT 2

#define ITEM_TEXTSTYLE_NORMAL 0
#define ITEM_TEXTSTYLE_BLINK 1
#define ITEM_TEXTSTYLE_SHADOWED 3
#define ITEM_TEXTSTYLE_SHADOWEDMORE 6
#define ITEM_TEXTSTYLE_MONOSPACE 128

#define WINDOW_BORDER_NONE 0
#define WINDOW_BORDER_FULL 1
#define WINDOW_BORDER_HORZ 2
#define WINDOW_BORDER_VERT 3
#define WINDOW_BORDER_KCGRADIENT 4
#define WINDOW_BORDER_RAISED 5
#define WINDOW_BORDER_SUNKEN 6

#define WINDOW_STYLE_EMPTY 0
#define WINDOW_STYLE_FILLED 1
#define WINDOW_STYLE_GRADIENT 2
#define WINDOW_STYLE_SHADER 3
#define WINDOW_STYLE_TEAMCOLOR 4
#define WINDOW_STYLE_DVAR_SHADER 5
#define WINDOW_STYLE_LOADBAR 6

#define MENU_TRUE 1
#define MENU_FALSE 0

#define HORIZONTAL_ALIGN_SUBLEFT 0
#define HORIZONTAL_ALIGN_LEFT 1
#define HORIZONTAL_ALIGN_CENTER 2
#define HORIZONTAL_ALIGN_RIGHT 3
#define HORIZONTAL_ALIGN_FULLSCREEN 4
#define HORIZONTAL_ALIGN_NOSCALE 5
#define HORIZONTAL_ALIGN_TO640 6
#define HORIZONTAL_ALIGN_CENTER_SAFEAREA 7
#define VERTICAL_ALIGN_SUBTOP 0
#define VERTICAL_ALIGN_TOP 1
#define VERTICAL_ALIGN_CENTER 2
#define VERTICAL_ALIGN_BOTTOM 3
#define VERTICAL_ALIGN_FULLSCREEN 4
#define VERTICAL_ALIGN_NOSCALE 5
#define VERTICAL_ALIGN_TO480 6
#define VERTICAL_ALIGN_CENTER_SAFEAREA 7

#define UI_FONT_DEFAULT 0
#define UI_FONT_NORMAL 1
#define UI_FONT_BIG 2
#define UI_FONT_SMALL 3
#define UI_FONT_BOLD 4
#define UI_FONT_CONSOLE 5
#define UI_FONT_OBJECTIVE 6

#define TEXTSIZE_DEFAULT 0.55
#define TEXTSIZE_SMALL 0.375
#define TEXTSIZE_TITLE 0.5833
)";
}

std::string templateMenu(const std::string& name) {
    return "// " + name + ".menu: a script menu.\n"
           "// In the level script: precachemenu( \"" + name + "\" ); before _load::main(), then\n"
           "//   level.player openpopupmenu( \"" + name + "\" );\n"
           "//   level.player waittill( \"menuresponse\", menu, response );   // \"yes\" / \"no\" below\n"
           "// (as common_scripts\\_elevator.gsc does with elevator_floor_selector)\n"
           "// Images: style WINDOW_STYLE_SHADER + background \"my_image\" uses zone_source/images/my_image.png (or .tga);\n"
           "// any other name is a stock material (\"white\", \"black\", ...).\n"
           "#include \"ui/menudef.h\"\n"
           "\n"
           "{\n"
           "\tmenuDef\n"
           "\t{\n"
           "\t\tname \"" + name + "\"\n"
           "\t\trect -150 -60 300 120 HORIZONTAL_ALIGN_CENTER VERTICAL_ALIGN_CENTER\n"
           "\t\tstyle WINDOW_STYLE_FILLED\n"
           "\t\tpopup\n"
           "\t\tbackcolor 0 0 0 0.75\n"
           "\t\tonESC { scriptMenuResponse \"no\"; close self; }\n"
           "\n"
           "\t\titemDef\n"
           "\t\t{\n"
           "\t\t\trect 0 10 300 30\n"
           "\t\t\tdecoration\n"
           "\t\t\tvisible 1\n"
           "\t\t\tforecolor 1 1 1 1\n"
           "\t\t\ttext \"" + name + "\"\n"
           "\t\t\ttextfont UI_FONT_DEFAULT\n"
           "\t\t\ttextalign ITEM_ALIGN_MIDDLE_CENTER\n"
           "\t\t\ttextscale 0.5\n"
           "\t\t}\n"
           "\t\titemDef\n"
           "\t\t{\n"
           "\t\t\ttype ITEM_TYPE_BUTTON\n"
           "\t\t\trect 20 70 120 30\n"
           "\t\t\tstyle WINDOW_STYLE_FILLED\n"
           "\t\t\tvisible 1\n"
           "\t\t\tforecolor 1 1 1 1\n"
           "\t\t\tbackcolor 0.2 0.2 0.2 1\n"
           "\t\t\ttext \"Yes\"\n"
           "\t\t\ttextalign ITEM_ALIGN_MIDDLE_CENTER\n"
           "\t\t\ttextscale 0.4\n"
           "\t\t\tmouseEnter { setItemColor self backcolor 0.4 0.4 0.4 1; }\n"
           "\t\t\tmouseExit { setItemColor self backcolor 0.2 0.2 0.2 1; }\n"
           "\t\t\taction { play \"mouse_click\"; scriptMenuResponse \"yes\"; close self; }\n"
           "\t\t}\n"
           "\t\titemDef\n"
           "\t\t{\n"
           "\t\t\ttype ITEM_TYPE_BUTTON\n"
           "\t\t\trect 160 70 120 30\n"
           "\t\t\tstyle WINDOW_STYLE_FILLED\n"
           "\t\t\tvisible 1\n"
           "\t\t\tforecolor 1 1 1 1\n"
           "\t\t\tbackcolor 0.2 0.2 0.2 1\n"
           "\t\t\ttext \"No\"\n"
           "\t\t\ttextalign ITEM_ALIGN_MIDDLE_CENTER\n"
           "\t\t\ttextscale 0.4\n"
           "\t\t\tmouseEnter { setItemColor self backcolor 0.4 0.4 0.4 1; }\n"
           "\t\t\tmouseExit { setItemColor self backcolor 0.2 0.2 0.2 1; }\n"
           "\t\t\taction { play \"mouse_click\"; scriptMenuResponse \"no\"; close self; }\n"
           "\t\t}\n"
           "\t}\n"
           "}\n";
}

}  // namespace menus
