// The icon-glyphs reader (icon_glyphs.h). C++17, the standard library only.
//
// Every entry of every pack that counts is kept in one list, from the least to the most: a question
// is answered from the list's end, so "which one counts" is the list's order and nothing else.
#include "icon_glyphs.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {

namespace fs = std::filesystem;

constexpr std::size_t kLargestJson = 4u * 1024u * 1024u;
constexpr int kLargestItem = 0xFFFFFFF;

// --- JSON: a whole text, or a reason and its line. A number is kept as its text. -------------------

struct Json {
    enum class Kind { Null, Bool, Number, String, Array, Object } kind = Kind::Null;
    std::string text;  // a string's, a number's as written, "true" or "false"
    std::vector<Json> array;
    std::vector<std::pair<std::string, Json>> object;

    const Json* find(const char* key) const {
        for (const auto& [k, v] : object) {
            if (k == key) {
                return &v;
            }
        }
        return nullptr;
    }
    std::string string(const char* key) const {
        const Json* v = find(key);
        return v != nullptr && v->kind == Kind::String ? v->text : std::string();
    }
};

class JsonReader {
public:
    explicit JsonReader(const std::string& text) : m_text(text) {}

    bool read(Json& out, std::string& why) {
        if (m_text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            m_at = 3;
        }
        bool ok = value(out, 0);
        if (ok) {
            space();
            ok = m_at == m_text.size() || fail("more after the end");
        }
        why = m_why;
        return ok;
    }

private:
    bool fail(const char* what) {
        const auto end = m_text.begin() + static_cast<std::ptrdiff_t>(std::min(m_at, m_text.size()));
        m_why = std::string(what) + " at line " + std::to_string(1 + std::count(m_text.begin(), end, '\n'));
        return false;
    }
    char peek() const { return m_at < m_text.size() ? m_text[m_at] : '\0'; }
    void space() {
        while (peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r') {
            ++m_at;
        }
    }
    bool take(char c) {
        space();
        if (peek() != c) {
            return false;
        }
        ++m_at;
        return true;
    }
    bool word(const char* w) {
        const std::size_t n = std::strlen(w);
        if (m_text.compare(m_at, n, w) != 0) {
            return false;
        }
        m_at += n;
        return true;
    }
    bool hex4(unsigned& out) {
        out = 0;
        for (int i = 0; i < 4; ++i, ++m_at) {
            const char c = peek();
            const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (digit < 0) {
                return false;
            }
            out = out * 16 + static_cast<unsigned>(digit);
        }
        return true;
    }
    static void utf8(std::string& out, unsigned cp) {
        const auto add = [&out](unsigned byte) { out += static_cast<char>(byte); };
        if (cp < 0x80) {
            add(cp);
        } else if (cp < 0x800) {
            add(0xC0 | (cp >> 6));
            add(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            add(0xE0 | (cp >> 12));
            add(0x80 | ((cp >> 6) & 0x3F));
            add(0x80 | (cp & 0x3F));
        } else {
            add(0xF0 | (cp >> 18));
            add(0x80 | ((cp >> 12) & 0x3F));
            add(0x80 | ((cp >> 6) & 0x3F));
            add(0x80 | (cp & 0x3F));
        }
    }
    bool string(std::string& out) {
        if (!take('"')) {
            return fail("no string");
        }
        while (m_at < m_text.size()) {
            const char c = m_text[m_at++];
            if (c == '"') {
                return true;
            }
            if (static_cast<unsigned char>(c) < 0x20) {
                return fail("a control character in a string");
            }
            if (c != '\\') {
                out += c;
                continue;
            }
            const char e = peek();
            ++m_at;
            static const std::string escapes = "\"\\/bfnrt";
            const std::size_t which = escapes.find(e);
            if (which != std::string::npos) {
                out += "\"\\/\b\f\n\r\t"[which];
                continue;
            }
            unsigned cp = 0;
            if (e != 'u' || !hex4(cp)) {
                return fail("a bad escape");
            }
            if (cp >= 0xD800 && cp < 0xE000) {
                unsigned low = 0;
                if (cp >= 0xDC00 || !word("\\u") || !hex4(low) || low < 0xDC00 || low >= 0xE000) {
                    return fail("half a character");
                }
                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
            }
            utf8(out, cp);
        }
        return fail("a string without its end");
    }
    bool number(std::string& out) {
        const std::size_t start = m_at;
        const auto digits = [this] {
            const std::size_t from = m_at;
            while (peek() >= '0' && peek() <= '9') {
                ++m_at;
            }
            return m_at > from;
        };
        if (peek() == '-') {
            ++m_at;
        }
        bool ok = digits();
        if (ok && peek() == '.') {
            ++m_at;
            ok = digits();
        }
        if (ok && (peek() == 'e' || peek() == 'E')) {
            ++m_at;
            if (peek() == '+' || peek() == '-') {
                ++m_at;
            }
            ok = digits();
        }
        out = m_text.substr(start, m_at - start);
        return ok || fail("no value");
    }
    bool value(Json& out, int depth) {
        if (depth > 32) {
            return fail("too deep");
        }
        space();
        if (peek() == '"') {
            out.kind = Json::Kind::String;
            return string(out.text);
        }
        if (take('{')) {
            out.kind = Json::Kind::Object;
            if (take('}')) {
                return true;
            }
            do {
                std::pair<std::string, Json> member;
                if (!string(member.first)) {
                    return false;
                }
                if (!take(':')) {
                    return fail("no ':' after a key");
                }
                if (!value(member.second, depth + 1)) {
                    return false;
                }
                out.object.push_back(std::move(member));
            } while (take(','));
            return take('}') || fail("no ',' or '}'");
        }
        if (take('[')) {
            out.kind = Json::Kind::Array;
            if (take(']')) {
                return true;
            }
            do {
                Json element;
                if (!value(element, depth + 1)) {
                    return false;
                }
                out.array.push_back(std::move(element));
            } while (take(','));
            return take(']') || fail("no ',' or ']'");
        }
        for (const char* w : {"true", "false"}) {
            if (word(w)) {
                out.kind = Json::Kind::Bool;
                out.text = w;
                return true;
            }
        }
        if (word("null")) {
            return true;
        }
        out.kind = Json::Kind::Number;
        return number(out.text);
    }

    const std::string& m_text;
    std::size_t m_at = 0;
    std::string m_why;
};

// --- Files. Paths are UTF-8 with "/" on every platform. --------------------------------------------

fs::path path(const std::string& utf8) { return fs::u8path(utf8); }

bool is_folder(const std::string& p) {
    std::error_code e;
    return !p.empty() && fs::is_directory(path(p), e);
}
bool is_file(const std::string& p) {
    std::error_code e;
    return fs::is_regular_file(path(p), e);
}

// The names in a folder, in the order of their bytes: the same on every platform.
std::vector<std::string> names(const std::string& folder, bool folders) {
    std::vector<std::string> out;
    std::error_code e;
    for (fs::directory_iterator it(path(folder), e), end; !e && it != end; it.increment(e)) {
        std::error_code ignored;
        if (folders ? it->is_directory(ignored) : it->is_regular_file(ignored)) {
            out.push_back(it->path().filename().u8string());
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

bool read_json(const std::string& file, Json& out, std::string& why) {
    std::error_code e;
    const auto size = fs::file_size(path(file), e);
    std::ifstream in(path(file), std::ios::binary);
    if (e || !in) {
        why = "cannot be read";
        return false;
    }
    if (size > kLargestJson) {
        why = "larger than 4 MB";
        return false;
    }
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (!JsonReader(text).read(out, why)) {
        return false;
    }
    if (out.kind != Json::Kind::Object) {
        why = "not an object";
        return false;
    }
    return true;
}

// A path below the pack's folder, written with "/": no way out of it, the same rule everywhere.
bool inside(const std::string& relative) {
    if (relative.empty() || relative.front() == '/' || relative.find_first_of("\\:") != std::string::npos) {
        return false;
    }
    return ("/" + relative + "/").find("/../") == std::string::npos;
}

bool is_glyph(const std::string& name) {
    if (name.size() < 5) {
        return false;
    }
    std::string end = name.substr(name.size() - 4);
    for (char& c : end) {
        c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    }
    return end == ".svg" || end == ".png";
}

// --- Ids. ------------------------------------------------------------------------------------------

bool whole_number(const std::string& digits, int base, int& out) {
    long long v = 0;
    for (const char c : digits) {
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 99;
        if (d >= base) {
            return false;
        }
        v = v * base + d;
        if (v > kLargestItem) {
            return false;
        }
    }
    out = static_cast<int>(v);
    return !digits.empty();
}

// A number, or hexadecimal text: with its 0x in format 2, with or without in format 1 and in the
// names of plain files.
bool read_item(const Json& v, bool bare_hex, int& out) {
    if (v.kind == Json::Kind::Number) {
        return whole_number(v.text, 10, out);
    }
    if (v.kind != Json::Kind::String) {
        return false;
    }
    const bool prefix = v.text.compare(0, 2, "0x") == 0 || v.text.compare(0, 2, "0X") == 0;
    return (prefix || bare_hex) && whole_number(v.text.substr(prefix ? 2 : 0), 16, out);
}

// --- Packs. ----------------------------------------------------------------------------------------

struct Pack {
    std::string name, from, author, license;
    int format = 0;
    bool base = false;
};

struct Level {
    int from = 1;
    std::string file, name;  // "": as the level below has it
    int crop = -1;           // -1: as the level below has it
};

struct Hint {
    std::string reader, key, value;  // reader "": for everyone
    int from = 1;                    // the level it holds from
};

struct Entry {
    Pack pack;
    int item = -1;
    std::string thing, category;
    std::vector<Level> levels;  // from level 1 up
    std::vector<std::string> only_if_name;
    std::vector<Hint> hints;
};

void read_block(const Json* block, const std::string& reader, int from, std::vector<Hint>& out) {
    if (block == nullptr) {
        return;
    }
    for (const auto& [key, v] : block->object) {
        if (v.kind == Json::Kind::String || v.kind == Json::Kind::Number || v.kind == Json::Kind::Bool) {
            out.push_back({reader, key, v.text, from});
        }
    }
}

// The "hints" and "readers" of a glyph, or of one of its levels.
void read_hints(const Json& v, int from, std::vector<Hint>& out) {
    read_block(v.find("hints"), "", from, out);
    if (const Json* const readers = v.find("readers")) {
        for (const auto& [reader, block] : readers->object) {
            read_block(&block, reader, from, out);
        }
    }
}

// "crop": -1 when it is not there. False when it is no truth value.
bool read_crop(const Json& v, int& out) {
    const Json* const crop = v.find("crop");
    if (crop == nullptr) {
        return true;
    }
    out = crop->text == "true" ? 1 : 0;
    return crop->kind == Json::Kind::Bool;
}

std::string hex(int item) {
    char text[16];
    std::snprintf(text, sizeof text, "0x%02X", static_cast<unsigned>(item));
    return text;
}

}  // namespace

struct icon_glyphs {
    std::string game, plugins, data;
    icon_glyphs_log log = nullptr;
    void* user = nullptr;
    std::vector<Entry> entries;  // from the least to the most

    void say(const std::string& line) const {
        if (log != nullptr) {
            log(user, line.c_str());
        }
    }

    // The entries of a pack made of plain files: <game>/<item>.svg or .png.
    void plain_files(const std::string& folder, const Pack& pack, std::vector<Entry>& out) const {
        const std::string of_game = folder + "/" + game;
        if (is_file(of_game + "/icons.json")) {
            return;  // a pack of its own that has a game's name
        }
        for (const std::string& name : names(of_game, false)) {
            if (!is_glyph(name)) {
                continue;
            }
            Json stem;
            stem.kind = Json::Kind::String;
            stem.text = name.substr(0, name.size() - 4);
            Entry entry;
            entry.pack = pack;
            if (!read_item(stem, true, entry.item)) {
                say("icon-glyphs: " + of_game + "/" + name + ": left out (its name is not an item in hexadecimal)");
                continue;
            }
            entry.levels.push_back({1, of_game + "/" + name, "", 1});
            out.push_back(std::move(entry));
        }
    }

    // One entry of icons.json. False with why it is left out; false with no reason: not for us.
    bool entry(const Json& v, const std::string& folder, const Pack& pack, Entry& out, std::string& why) const {
        if (v.string("game") != game) {
            return false;
        }
        const bool old = pack.format == 1;
        out.pack = pack;
        out.thing = v.string(old ? "special" : "thing");
        const Json* const item = v.find("item");
        if (item != nullptr && !read_item(*item, old, out.item)) {
            why = "its \"item\" is not a number or \"0x...\"";
            return false;
        }
        if (item == nullptr && out.thing.empty()) {
            why = "it has no \"item\" and no \"thing\"";
            return false;
        }
        if (old && item != nullptr) {
            out.thing.clear();  // format 1 has one or the other
        }
        const auto file = [&folder, &why](const std::string& glyph, std::string& full) {
            full = folder + "/" + glyph;
            if (!inside(glyph) || !is_glyph(glyph)) {
                why = "its \"glyph\" is not an .svg or .png inside the pack";
            } else if (!is_file(full)) {
                why = "there is no file " + glyph;
            }
            return why.empty();
        };
        Level first;
        if (!file(v.string("glyph"), first.file)) {
            return false;
        }
        first.name = v.string("name");
        if (!old && !read_crop(v, first.crop)) {
            why = "its \"crop\" is not true or false";
            return false;
        }
        out.levels.push_back(first);
        out.category = v.string("category");
        if (const Json* const only = v.find("only_if_name")) {
            for (const Json& name : only->array) {
                if (name.kind == Json::Kind::String) {
                    out.only_if_name.push_back(name.text);
                }
            }
            if (out.only_if_name.empty()) {
                why = "its \"only_if_name\" is not a list of names";
                return false;
            }
        }
        if (old) {
            static const char wheel[] = "spiral-weapon-wheel";
            for (const char* key : {"wash", "glyph_color", "selected_glyph_color"}) {
                if (!v.string(key).empty()) {
                    out.hints.push_back({wheel, key, v.string(key), 1});
                }
            }
            if (!v.string("wrap").empty()) {
                out.hints.push_back({"", "wrap", v.string("wrap"), 1});
            }
            if (out.category == "gold") {
                out.category = "weapon";
                out.hints.push_back({wheel, "category", "gold", 1});
            }
            return true;
        }
        read_hints(v, 1, out.hints);
        if (const Json* const levels = v.find("levels")) {
            for (const Json& l : levels->array) {
                Level level;
                const Json* const from = l.find("from");
                const bool ok = from != nullptr && from->kind == Json::Kind::Number && whole_number(from->text, 10, level.from) && level.from >= 2;
                if (!ok) {
                    why = "a level's \"from\" is not a number from 2 up";
                    return false;
                }
                if (l.find("glyph") != nullptr && !file(l.string("glyph"), level.file)) {
                    return false;
                }
                level.name = l.string("name");
                if (!read_crop(l, level.crop)) {
                    why = "a level's \"crop\" is not true or false";
                    return false;
                }
                read_hints(l, level.from, out.hints);
                out.levels.push_back(level);
            }
            std::stable_sort(out.levels.begin(), out.levels.end(), [](const Level& a, const Level& b) { return a.from < b.from; });
        }
        return true;
    }

    // Reads the pack in `folder`, if there is one, into `base` or `normal`.
    void pack(const std::string& folder, const std::string& from, const std::string& fallback_name, std::vector<Entry>& base,
              std::vector<Entry>& normal) const {
        if (!is_folder(folder)) {
            return;
        }
        Pack pack;
        pack.from = from;
        pack.name = fallback_name;
        std::vector<Entry> found;
        const std::string file = folder + "/icons.json";
        if (!is_file(file)) {
            plain_files(folder, pack, found);
        } else {
            Json root;
            std::string why;
            if (!read_json(file, root, why)) {
                say("icon-glyphs: " + file + ": left out (" + why + ")");
                return;
            }
            const Json* const format = root.find("format");
            const bool known = format != nullptr && format->kind == Json::Kind::Number && whole_number(format->text, 10, pack.format) &&
                               pack.format >= 1 && pack.format <= ICON_GLYPHS_FORMAT;
            if (!known) {
                say("icon-glyphs: " + file + ": left out (its format is not one of 1 to " + std::to_string(ICON_GLYPHS_FORMAT) + ")");
                return;
            }
            if (!root.string("name").empty()) {
                pack.name = root.string("name");
            }
            pack.author = root.string("author");
            pack.license = root.string("license");
            const Json* const is_base = root.find("base");
            pack.base = pack.format >= 2 && is_base != nullptr && is_base->kind == Json::Kind::Bool && is_base->text == "true";
            const char* const key = pack.format == 1 ? "icons" : "glyphs";
            const Json* const list = root.find(key);
            if (list == nullptr || list->kind != Json::Kind::Array) {
                say("icon-glyphs: " + file + ": left out (no \"" + key + "\" list)");
                return;
            }
            int n = 0;
            for (const Json& v : list->array) {
                ++n;
                Entry e;
                std::string left_out;
                if (entry(v, folder, pack, e, left_out)) {
                    found.push_back(std::move(e));
                } else if (!left_out.empty()) {
                    say("icon-glyphs: " + file + ", entry " + std::to_string(n) + ": left out (" + left_out + ")");
                }
            }
        }
        if (found.empty()) {
            return;
        }
        say("icon-glyphs: \"" + pack.name + "\" (" + from + ")" + (pack.author.empty() ? "" : " by " + pack.author) +
            (pack.license.empty() ? "" : ", licence " + pack.license) + ": " + std::to_string(found.size()) + " for " + game +
            (pack.base ? ", a base pack" : ""));
        std::vector<Entry>& into = pack.base ? base : normal;
        into.insert(into.end(), std::make_move_iterator(found.begin()), std::make_move_iterator(found.end()));
    }

    void read() {
        std::vector<Entry> base, normal;
        if (!plugins.empty()) {
            // The launcher's list: the order the mods load in, and which are on.
            Json list;
            std::string why;
            const std::string file = plugins + "/plugins.json";
            if (is_file(file) && !read_json(file, list, why)) {
                say("icon-glyphs: " + file + ": " + why);
            }
            std::vector<std::string> on, listed;
            if (const Json* const mods = list.find("mods")) {
                for (const Json& m : mods->array) {
                    const std::string id = m.string("id");
                    const Json* const enabled = m.find("enabled");
                    if (id.empty() || id.find_first_of("/\\:") != std::string::npos || id == "." || id == "..") {
                        continue;
                    }
                    listed.push_back(id);
                    if (enabled != nullptr && enabled->text == "true") {
                        on.push_back(id);
                    }
                }
            }
            // Format 1's packs in folders that are no mods.
            for (const std::string& id : names(plugins, true)) {
                if (std::find(listed.begin(), listed.end(), id) == listed.end() && !is_file(plugins + "/" + id + "/openrac-mod.json")) {
                    pack(plugins + "/" + id + "/spiral-wheel-icons", "mod:" + id, id, base, normal);
                }
            }
            for (const std::string& id : on) {
                const std::string mod = plugins + "/" + id;
                pack(mod + "/spiral-wheel-icons", "mod:" + id, id, base, normal);
                Json manifest;
                std::string ignored;
                if (is_file(mod + "/openrac-mod.json") && read_json(mod + "/openrac-mod.json", manifest, ignored)) {
                    const std::string assets = manifest.string("assets");
                    if (inside(assets)) {
                        pack(mod + "/" + assets + "/icon-glyphs", "mod:" + id, id, base, normal);
                    }
                }
                pack(mod + "/icon-glyphs", "mod:" + id, id, base, normal);
            }
            // The player's place before format 2.
            pack(plugins + "/spiral-weapon-wheel/icons", "player:spiral-weapon-wheel/icons", "spiral-weapon-wheel/icons", base, normal);
        }
        if (!data.empty()) {
            const std::string own = data + "/icon-glyphs";
            for (const std::string& name : names(own, true)) {
                pack(own + "/" + name, "player:" + name, name, base, normal);
            }
            pack(own, "player:icon-glyphs", "icon-glyphs", base, normal);
        }
        base.insert(base.end(), std::make_move_iterator(normal.begin()), std::make_move_iterator(normal.end()));
        entries = std::move(base);
    }

    // The next entry for `ask` below `end`, the most first; nullptr when there is none.
    const Entry* next(const icon_glyphs_ask& ask, std::size_t& end) const {
        const std::string thing = ask.thing != nullptr ? ask.thing : "";
        const int item = ask.item < 0 ? -1 : ask.item;
        while (end > 0) {
            const Entry& e = entries[--end];
            if (e.item != item || e.thing != thing || (item < 0 && thing.empty())) {
                continue;
            }
            if (ask.name != nullptr && !e.only_if_name.empty() &&
                std::find(e.only_if_name.begin(), e.only_if_name.end(), ask.name) == e.only_if_name.end()) {
                continue;
            }
            return &e;
        }
        return nullptr;
    }
};

namespace {

// The caller's question in this build's shape, whatever size theirs has.
icon_glyphs_ask whole(const icon_glyphs_ask* ask) {
    icon_glyphs_ask out = {};
    out.item = -1;
    if (ask != nullptr) {
        std::memcpy(&out, ask, std::min<std::size_t>(ask->size, sizeof out));
    }
    return out;
}

std::string folder_text(const char* given) {
    std::string out = given != nullptr ? given : "";
    std::replace(out.begin(), out.end(), '\\', '/');
    while (out.size() > 1 && out.back() == '/') {
        out.pop_back();
    }
    return out;
}

}  // namespace

extern "C" {

icon_glyphs* icon_glyphs_open(const icon_glyphs_where* where, icon_glyphs_log log, void* user) {
    try {
        icon_glyphs_where w = {};
        if (where != nullptr) {
            std::memcpy(&w, where, std::min<std::size_t>(where->size, sizeof w));
        }
        if (w.game == nullptr || w.game[0] == '\0' || std::strpbrk(w.game, "/\\.:") != nullptr) {
            return nullptr;
        }
        icon_glyphs* const packs = new icon_glyphs;
        packs->game = w.game;
        packs->plugins = folder_text(w.plugins);
        packs->data = folder_text(w.data);
        if (w.data == nullptr && !packs->plugins.empty()) {
            packs->data = path(packs->plugins).parent_path().u8string();
        }
        packs->log = log;
        packs->user = user;
        icon_glyphs_read(packs);
        return packs;
    } catch (...) {
        return nullptr;
    }
}

void icon_glyphs_close(icon_glyphs* packs) { delete packs; }

int icon_glyphs_read(icon_glyphs* packs) {
    if (packs == nullptr) {
        return 0;
    }
    try {
        packs->read();
    } catch (...) {
        packs->entries.clear();
    }
    return static_cast<int>(packs->entries.size());
}

int icon_glyphs_find(const icon_glyphs* packs, const icon_glyphs_ask* ask, icon_glyph* out) {
    if (packs == nullptr || out == nullptr) {
        return 0;
    }
    try {
        const icon_glyphs_ask a = whole(ask);
        std::size_t end = packs->entries.size();
        const Entry* const e = packs->next(a, end);
        if (e == nullptr) {
            return 0;
        }
        icon_glyph g = {};
        g.size = out->size;
        g.file = g.name = "";
        g.level = 1;
        g.asked = std::max(a.level, 1);
        g.crop = 1;
        for (const Level& l : e->levels) {
            if (l.from > g.asked) {
                break;
            }
            if (!l.file.empty()) {
                g.file = l.file.c_str();
                g.level = l.from;
            }
            if (!l.name.empty()) {
                g.name = l.name.c_str();
            }
            if (l.crop >= 0) {
                g.crop = l.crop;
            }
        }
        g.category = e->category.c_str();
        g.pack = e->pack.name.c_str();
        g.from = e->pack.from.c_str();
        g.author = e->pack.author.c_str();
        g.license = e->pack.license.c_str();
        g.format = e->pack.format;
        g.entry = e;
        std::memcpy(out, &g, std::min<std::size_t>(out->size, sizeof g));
        return 1;
    } catch (...) {
        return 0;
    }
}

int icon_glyphs_who(const icon_glyphs* packs, const icon_glyphs_ask* ask, char* out, uint32_t size) {
    if (out != nullptr && size > 0) {
        out[0] = '\0';
    }
    if (packs == nullptr) {
        return 0;
    }
    try {
        const icon_glyphs_ask a = whole(ask);
        std::string line;
        std::size_t end = packs->entries.size();
        while (const Entry* const e = packs->next(a, end)) {
            if (line.empty()) {
                line = packs->game;
                line += a.item >= 0 ? " item " + hex(a.item) : std::string();
                line += e->thing.empty() ? std::string() : " " + e->thing;
                line += a.level > 0 ? " level " + std::to_string(a.level) : std::string();
                line += ": ";
            } else {
                line += ", over ";
            }
            line += "\"" + e->pack.name + "\" (" + e->pack.from + ")";
        }
        if (out != nullptr && size > 0) {
            std::snprintf(out, size, "%s", line.c_str());
        }
        return static_cast<int>(line.size());
    } catch (...) {
        return 0;
    }
}

const char* icon_glyphs_hint(const icon_glyph* glyph, const char* reader, const char* key) {
    // A caller from before a later member has a smaller structure: `entry` is all this needs.
    if (glyph == nullptr || glyph->size < offsetof(icon_glyph, entry) + sizeof(glyph->entry) || glyph->entry == nullptr || key == nullptr) {
        return nullptr;
    }
    const Hint* best = nullptr;
    for (const Hint& h : static_cast<const Entry*>(glyph->entry)->hints) {
        if (h.from <= glyph->asked && (best == nullptr || h.from > best->from) && h.reader == (reader != nullptr ? reader : "") && h.key == key) {
            best = &h;
        }
    }
    return best != nullptr ? best->value.c_str() : nullptr;
}

}  // extern "C"
