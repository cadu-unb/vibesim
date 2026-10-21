// .vsim text format:
//   vsim 1
//   main <circuit name>
//   circuit <name>
//   c <TypeName> <x> <y> <facing> key=value ...
//   w <x1> <y1> <x2> <y2>
//   end
// Strings are percent-encoded so every record stays on one whitespace-separated line.
export module vs.io;
import std;
import vs.model;

namespace vs {

std::string enc(std::string_view s) {
    std::string o;
    for (unsigned char ch : s) {
        if (ch <= ' ' || ch == '%' || ch == '=' || ch >= 127) o += std::format("%{:02X}", ch);
        else o += char(ch);
    }
    return o.empty() ? "%" : o; // lone '%' = empty string
}

std::string dec(std::string_view s) {
    if (s == "%") return {};
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            o += char(std::stoi(std::string(s.substr(i + 1, 2)), nullptr, 16));
            i += 2;
        } else o += s[i];
    }
    return o;
}

std::vector<std::string_view> split_ws(std::string_view line) {
    std::vector<std::string_view> out;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r')) ++i;
        std::size_t j = i;
        while (j < line.size() && line[j] != ' ' && line[j] != '\t' && line[j] != '\r') ++j;
        if (j > i) out.push_back(line.substr(i, j - i));
        i = j;
    }
    return out;
}

u64 parse_u64(std::string_view s, int base = 10) {
    u64 v = 0;
    std::from_chars(s.data(), s.data() + s.size(), v, base);
    return v;
}

i32 parse_i32(std::string_view s) {
    i32 v = 0;
    std::from_chars(s.data(), s.data() + s.size(), v);
    return v;
}

void write_component(std::string& o, const Component& c) {
    const Props d = make_component(c.type).p;
    const auto& p = c.p;
    o += std::format("c {} {} {} {}", enc(info(c.type).name), c.pos.x, c.pos.y, int(c.facing));
    if (p.width != d.width) o += std::format(" width={}", p.width);
    if (p.inputs != d.inputs) o += std::format(" inputs={}", p.inputs);
    if (p.sel != d.sel) o += std::format(" sel={}", p.sel);
    if (p.width2 != d.width2) o += std::format(" width2={}", p.width2);
    if (p.mode != d.mode) o += std::format(" mode={}", p.mode);
    if (p.negate != d.negate) o += std::format(" negate={:x}", p.negate);
    if (p.value != d.value) o += std::format(" value={:x}", p.value);
    if (p.hi != d.hi) o += std::format(" hi={}", p.hi);
    if (p.lo != d.lo) o += std::format(" lo={}", p.lo);
    if (p.color != d.color) o += std::format(" color={:08x}", p.color);
    if (p.label != d.label) o += std::format(" label={}", enc(p.label));
    if (!p.sub.empty()) o += std::format(" sub={}", enc(p.sub));
    if (c.type == CompType::Splitter) {
        o += " bitmap=";
        for (std::size_t i = 0; i < p.bitmap.size(); ++i) o += std::format("{}{}", i ? "," : "", int(p.bitmap[i]));
    }
    if (!p.data.empty()) {
        // trim trailing zeros
        std::size_t n = p.data.size();
        while (n && p.data[n - 1] == 0) --n;
        if (n) {
            o += " data=";
            for (std::size_t i = 0; i < n; ++i) o += std::format("{}{:x}", i ? "," : "", p.data[i]);
        }
    }
    o += '\n';
}

} // namespace vs

export namespace vs {

std::string save_project(const Project& proj) {
    std::string o = "vsim 1\n";
    if (!proj.circuits.empty()) o += std::format("main {}\n", enc(proj.circuits[proj.main].name));
    for (auto& c : proj.circuits) {
        o += std::format("circuit {}\n", enc(c.name));
        for (auto& k : c.comps) write_component(o, k);
        for (auto& w : c.wires) o += std::format("w {} {} {} {}\n", w.a.x, w.a.y, w.b.x, w.b.y);
        o += "end\n";
    }
    return o;
}

std::expected<Project, std::string> load_project(std::string_view text) {
    Project proj;
    Circuit* cur = nullptr;
    std::string main_name;
    int lineno = 0;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string_view::npos) nl = text.size();
        std::string_view line = text.substr(pos, nl - pos);
        pos = nl + 1;
        ++lineno;
        auto t = split_ws(line);
        if (t.empty() || t[0].starts_with('#')) continue;
        auto err = [&](std::string_view m) { return std::unexpected(std::format("line {}: {}", lineno, m)); };
        if (t[0] == "vsim") continue;
        if (t[0] == "main" && t.size() >= 2) { main_name = dec(t[1]); continue; }
        if (t[0] == "circuit" && t.size() >= 2) {
            proj.circuits.push_back({});
            cur = &proj.circuits.back();
            cur->name = dec(t[1]);
            continue;
        }
        if (t[0] == "end") { cur = nullptr; continue; }
        if (!cur) return err("record outside circuit");
        if (t[0] == "w" && t.size() >= 5) {
            Vec2i a{parse_i32(t[1]), parse_i32(t[2])}, b{parse_i32(t[3]), parse_i32(t[4])};
            if (a.x != b.x && a.y != b.y) return err("diagonal wire");
            if (a != b) cur->wires.push_back(Wire::make(a, b));
            continue;
        }
        if (t[0] == "c" && t.size() >= 5) {
            auto type = type_from_name(dec(t[1]));
            if (!type) return err(std::format("unknown component '{}'", dec(t[1])));
            Component c = make_component(*type);
            c.pos = {parse_i32(t[2]), parse_i32(t[3])};
            c.facing = u8(parse_i32(t[4]) & 3);
            auto& p = c.p;
            for (std::size_t i = 5; i < t.size(); ++i) {
                auto eq = t[i].find('=');
                if (eq == std::string_view::npos) continue;
                auto k = t[i].substr(0, eq), v = t[i].substr(eq + 1);
                if (k == "width") p.width = u8(std::clamp<u64>(parse_u64(v), 1, 64));
                else if (k == "inputs") p.inputs = u8(std::clamp<u64>(parse_u64(v), 1, 64));
                else if (k == "sel") p.sel = u8(std::clamp<u64>(parse_u64(v), 1, 24));
                else if (k == "width2") p.width2 = u8(std::clamp<u64>(parse_u64(v), 1, 64));
                else if (k == "mode") p.mode = u8(parse_u64(v));
                else if (k == "negate") p.negate = u32(parse_u64(v, 16));
                else if (k == "value") p.value = parse_u64(v, 16);
                else if (k == "hi") p.hi = u32(std::max<u64>(1, parse_u64(v)));
                else if (k == "lo") p.lo = u32(std::max<u64>(1, parse_u64(v)));
                else if (k == "color") p.color = u32(parse_u64(v, 16));
                else if (k == "label") p.label = dec(v);
                else if (k == "sub") p.sub = dec(v);
                else if (k == "bitmap" || k == "data") {
                    std::size_t s = 0;
                    if (k == "bitmap") p.bitmap.clear(); else p.data.clear();
                    while (s <= v.size()) {
                        auto e = v.find(',', s);
                        if (e == std::string_view::npos) e = v.size();
                        auto item = v.substr(s, e - s);
                        if (k == "bitmap") p.bitmap.push_back(u8(parse_u64(item)));
                        else p.data.push_back(parse_u64(item, 16));
                        s = e + 1;
                    }
                }
            }
            if (c.type == CompType::Splitter && p.bitmap.size() != p.width) default_bitmap(p);
            cur->add(std::move(c));
            continue;
        }
        return err(std::format("unrecognized record '{}'", t[0]));
    }
    if (proj.circuits.empty()) proj.circuits.push_back({.name = "main"});
    if (!main_name.empty()) proj.main = std::max(0, proj.find(main_name));
    return proj;
}

bool save_file(const Project& p, const std::string& path) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    auto s = save_project(p);
    f.write(s.data(), std::streamsize(s.size()));
    return bool(f);
}

std::expected<Project, std::string> load_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return std::unexpected("cannot open " + path);
    std::stringstream ss;
    ss << f.rdbuf();
    return load_project(ss.str());
}

} // namespace vs
