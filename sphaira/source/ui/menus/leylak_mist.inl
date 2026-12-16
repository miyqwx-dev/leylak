// the lock screen clocks of Project Mist. a part of leylak.cpp.
//
// their layouts are those of packages_apps_Mistify (Apache License 2.0), made
// into romfs:/leylak/duzenler.txt by work/leylak_mist.py. this lays them out
// the way Android does, and draws them with the colours of the theme.

namespace {

// the fonts of the user, under the names they have in Mistify.
constexpr const char* FONT_DIR = "/config/sphaira/leylak_fonts/";
// the screen of a phone, in dp.
constexpr float PHONE_W = 392, PHONE_H = 560;
constexpr float MATCH = -1, WRAP = -2;

auto ReadAll(const std::string& path) -> std::vector<u8> {
    std::vector<u8> out;
    if (const auto f = std::fopen(path.c_str(), "rb")) {
        std::fseek(f, 0, SEEK_END);
        const auto size = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        if (size > 0) out.resize(size);
        if (out.empty() || std::fread(out.data(), 1, out.size(), f) != out.size()) out.clear();
        std::fclose(f);
    }
    return out;
}

// upper case, the turkish way.
auto Upper(const std::string& in) -> std::string {
    const bool turkish = leylak_lang::Turkish();
    static const std::pair<const char*, const char*> letters[]{{"ç", "Ç"}, {"ğ", "Ğ"}, {"ı", "I"}, {"ö", "Ö"}, {"ş", "Ş"}, {"ü", "Ü"}};
    std::string out;
    for (size_t i = 0; i < in.size();) {
        const auto found = std::ranges::find_if(letters, [&](const auto& l) { return !in.compare(i, 2, l.first); });
        if (found != std::end(letters)) {
            out += found->second;
            i += 2;
        } else {
            if (in[i] == 'i' && turkish) out += "İ";
            else out += static_cast<char>(std::toupper(static_cast<unsigned char>(in[i])));
            i++;
        }
    }
    return out;
}

// a number as it is said.
auto Say(int v) -> std::string {
    static constexpr const char* ones[]{"", "bir", "iki", "üç", "dört", "beş", "altı", "yedi", "sekiz", "dokuz"};
    static constexpr const char* tens[]{"", "on", "yirmi", "otuz", "kırk", "elli"};
    if (!leylak_lang::Turkish()) {
        static constexpr const char* low[]{"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve",
            "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"};
        static constexpr const char* high[]{"", "", "twenty", "thirty", "forty", "fifty"};
        return v < 20 ? low[v] : std::string{high[v / 10]} + (v % 10 ? std::string{" "} + low[v % 10] : "");
    }
    std::string out = tens[v / 10];
    if (v % 10) out += (out.empty() ? "" : " ") + std::string{ones[v % 10]};
    return out.empty() ? std::string{"sıfır"} : out;
}

// the date and time formats of Android. the day goes before the month.
auto FormatTime(const std::string& format, const tm& t) -> std::string {
    static constexpr const char* short_days[]{"Paz", "Pzt", "Sal", "Çar", "Per", "Cum", "Cmt"};
    static constexpr const char* short_months[]{"Oca", "Şub", "Mar", "Nis", "May", "Haz", "Tem", "Ağu", "Eyl", "Eki", "Kas", "Ara"};
    const bool tr = leylak_lang::Turkish();
    const int day = std::clamp(t.tm_wday, 0, 6), month = std::clamp(t.tm_mon, 0, 11);
    std::string out;
    for (size_t i = 0; i < format.size();) {
        const char c = format[i];
        size_t n = 1;
        while (i + n < format.size() && format[i + n] == c) n++;
        char buf[16]{};
        const auto number = [&](int v) { std::snprintf(buf, sizeof(buf), n > 1 ? "%02d" : "%d", v); out += buf; };
        switch (c) {
            case 'H': case 'k': case 'h': case 'K': number(t.tm_hour); break;
            case 'm': number(t.tm_min); break;
            case 's': number(t.tm_sec); break;
            case 'E': out += !tr ? std::string{DAYS_EN[day]}.substr(0, n > 3 ? 9 : 3) : n > 3 ? DAYS[day] : short_days[day]; break;
            case 'd': number(t.tm_mday); break;
            case 'M': if (n > 2 && !tr) out += std::string{MONTHS_EN[month]}.substr(0, n > 3 ? 9 : 3); else if (n > 3) out += MONTHS[month]; else if (n > 2) out += short_months[month]; else number(month + 1); break;
            case 'y': out += std::to_string(n == 2 ? t.tm_year % 100 : t.tm_year + 1900); break;
            case 'a': out += t.tm_hour < 12 ? (tr ? "ÖÖ" : "AM") : tr ? "ÖS" : "PM"; break;
            default: out.append(n, c); break;
        }
        i += n;
    }
    return out;
}

} // namespace

// reads the layouts, once.
void Launcher::LoadMist() {
    if (m_mist_read) return;
    m_mist_read = true;
    if (R_FAILED(romfsInit())) return;
    ON_SCOPE_EXIT(romfsExit());
    const auto data = ReadAll("romfs:/leylak/duzenler.txt");
    std::istringstream in{std::string(data.begin(), data.end())};
    std::string line;
    std::vector<int> parents;
    const auto size = [](const std::string& s) { return s == "m" ? MATCH : s == "w" ? WRAP : std::strtof(s.c_str(), nullptr); };
    while (std::getline(in, line)) {
        std::istringstream words{line};
        std::string word;
        if (line.starts_with("font ")) {
            MistFont f;
            std::string name;
            words >> word >> name >> f.file >> f.own >> f.asc >> f.desc >> f.top >> f.bottom >> f.wide >> f.tall >> f.cap;
            m_mist_fonts.emplace(name, f);
            continue;
        }
        if (line.starts_with("# ")) {
            m_mist.emplace_back().name = line.substr(2);
            parents.clear();
            continue;
        }
        if (m_mist.empty()) continue;
        auto& nodes = m_mist.back().nodes;
        MistNode n;
        // the text is the last, with all of its spaces.
        if (const auto at = line.find(" t="); at != std::string::npos) {
            n.text = line.substr(at + 3);
            words.str(line.substr(0, at));
        }
        int depth{};
        std::string w, h;
        words >> depth >> n.kind >> w >> h;
        n.w = size(w);
        n.h = size(h);
        while (words >> word) {
            const auto eq = word.find('=');
            const auto key = word.substr(0, eq), value = eq == std::string::npos ? std::string{} : word.substr(eq + 1);
            const float number = std::strtof(value.c_str(), nullptr);
            if (key == "m") std::sscanf(value.c_str(), "%f,%f,%f,%f", &n.m[0], &n.m[1], &n.m[2], &n.m[3]);
            else if (key == "p") std::sscanf(value.c_str(), "%f,%f,%f,%f", &n.p[0], &n.p[1], &n.p[2], &n.p[3]);
            else if (key == "g" && value.size() == 2) n.g[0] = value[0], n.g[1] = value[1];
            else if (key == "lg" && value.size() == 2) n.lg[0] = value[0], n.lg[1] = value[1];
            else if (key == "v") n.vertical = true;
            else if (key == "wt") n.weight = number;
            else if (key == "a") n.alpha = number;
            else if (key == "r") n.turn = number;
            else if (key == "mw") n.min_w = number;
            else if (key == "mh") n.min_h = number;
            else if (key == "b") n.back = value;
            else if (key == "id") n.id = value;
            else if (key == "bl") n.below = value;
            else if (key == "ab") n.above = value;
            else if (key == "to") n.after = value;
            else if (key == "al") n.align = value;
            else if (key == "ic") n.icon = value;
            else if (key == "c") n.colour = value;
            else if (key == "f") n.font = value;
            else if (key == "s") n.size = number;
            else if (key == "ls") n.spacing = number;
            else if (key == "up") n.upper = true;
            else if (key == "np") n.tight = true;
        }
        parents.resize(std::min<size_t>(depth, parents.size()));
        const int index = nodes.size();
        if (!parents.empty()) nodes[parents.back()].children.push_back(index);
        parents.push_back(index);
        nodes.emplace_back(std::move(n));
    }
}

auto Launcher::FindFont(const std::string& name) -> MistFont& {
    static MistFont standard{"", "", .927f, .244f, 1.056f, .271f, 1, 1, .711f, 0};
    const auto it = m_mist_fonts.find(name);
    if (name.empty() || it == m_mist_fonts.end()) {
        if (!standard.handle) standard.handle = nvgFindFont(m_vg, "Standard");
        return standard;
    }
    auto& f = it->second;
    if (f.handle) return f;
    f.handle = -1;
    // the one of the rom itself, if the user has put it there.
    std::vector<u8> data;
    if (f.own != "-") fs::FsNativeSd().read_entire_file((FONT_DIR + f.own).c_str(), data);
    if (data.size() > 1000) {
        f.wide = f.tall = 1;
    } else if (const auto same = std::ranges::find_if(m_mist_fonts, [&](const auto& o) { return o.second.file == f.file && o.second.handle > 0 && !o.second.is_own; }); same != m_mist_fonts.end()) {
        f.handle = same->second.handle;
        return f;
    } else {
        if (R_FAILED(romfsInit())) return f;
        ON_SCOPE_EXIT(romfsExit());
        data = ReadAll("romfs:/leylak/yazi/" + f.file + ".ttf");
    }
    if (data.empty()) return f;
    f.is_own = f.wide == 1 && f.tall == 1;
    // nanovg frees it.
    const auto copy = static_cast<u8*>(std::malloc(data.size()));
    if (!copy) return f;
    std::memcpy(copy, data.data(), data.size());
    const int handle = nvgCreateFontMem(m_vg, ("leylak_" + name).c_str(), copy, data.size(), 1);
    if (handle < 0) return f;
    f.handle = handle;
    // it may not have all of the turkish letters.
    nvgAddFallbackFontId(m_vg, handle, nvgFindFont(m_vg, "Standard"));
    return f;
}

auto Launcher::MistText(const MistNode& n) -> std::string {
    const auto& t = m_data.tm;
    std::string out;
    if (n.text == "@saat") out = TimeText(t);
    else if (n.text == "@saatyazi") out = homebrew::Say(t.tm_hour);
    else if (n.text == "@dakikayazi") out = t.tm_min ? homebrew::Say(t.tm_min) : "tam";
    else if (n.text == "@ses") out = "%" + std::to_string(std::lround(m_device.volume * 100));
    else if (n.text == "@pil") out = m_has_battery ? "%" + std::to_string(m_battery) : "";
    else if (n.text == "@kullanici") out = "Leylak";
    else out = n.text.starts_with('%') ? FormatTime(n.text.substr(1), t) : Tr(n.text);
    if (out.starts_with('%')) out = Tr(out);
    return n.upper ? Upper(out) : out;
}

// how wide the text is, in dp.
auto Launcher::MistWidth(const MistNode& n) -> float {
    const auto& f = FindFont(n.font);
    if (f.handle < 0) return 0;
    nvgSave(m_vg);
    nvgResetTransform(m_vg);
    nvgFontFaceId(m_vg, f.handle);
    // measured large, as the steps of small letters are coarse.
    nvgFontSize(m_vg, 100);
    nvgTextLetterSpacing(m_vg, n.spacing * 100 / f.wide);
    nvgTextAlign(m_vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
    const float w = nvgTextBounds(m_vg, 0, 0, MistText(n).c_str(), nullptr, nullptr);
    nvgRestore(m_vg);
    return w / 100 * n.size * f.wide;
}

// the size of a view. what it may take has no margins in it, and is_w and is_h
// say whether it has to take all of that.
void Launcher::MistMeasure(std::vector<MistNode>& nodes, int index, float room_w, bool is_w, float room_h, bool is_h) {
    auto& n = nodes[index];
    const auto own = [](float v, float room, bool exact) { return std::pair{v >= 0 ? v : room, v >= 0 || (v == MATCH && exact)}; };
    const auto [w, fix_w] = own(n.w, room_w, is_w);
    const auto [h, fix_h] = own(n.h, room_h, is_h);
    const float in_w = std::max(0.f, w - n.p[0] - n.p[2]), in_h = std::max(0.f, h - n.p[1] - n.p[3]);
    float need_w = 0, need_h = 0;
    const auto child = [&](int c, float left_w, bool exact_w, float left_h, bool exact_h) {
        const auto& m = nodes[c].m;
        MistMeasure(nodes, c, std::max(0.f, left_w - m[0] - m[2]), exact_w, std::max(0.f, left_h - m[1] - m[3]), exact_h);
    };
    const auto wide = [&](int c) { return nodes[c].mw + nodes[c].m[0] + nodes[c].m[2]; };
    const auto high = [&](int c) { return nodes[c].mh + nodes[c].m[1] + nodes[c].m[3]; };

    switch (n.kind) {
        case 'C': {
            const auto& f = FindFont(n.font);
            need_w = MistWidth(n);
            need_h = n.size * (n.tight ? f.asc + f.desc : f.top + f.bottom);
            break;
        }
        case 'I': need_w = need_h = 24; break;
        case 'A': need_w = need_h = 160; break;
        case 'L': {
            float weights = 0;
            const auto pass = [&] {
                need_w = need_h = 0;
                for (const int c : n.children) {
                    if (n.vertical) need_h += high(c), need_w = std::max(need_w, wide(c));
                    else need_w += wide(c), need_h = std::max(need_h, high(c));
                }
            };
            float used = 0;
            for (const int c : n.children) {
                weights += nodes[c].weight;
                child(c, n.vertical ? in_w : std::max(0.f, in_w - used), fix_w, n.vertical ? std::max(0.f, in_h - used) : in_h, fix_h);
                used += n.vertical ? high(c) : wide(c);
            }
            pass();
            if (weights > 0 && (n.vertical ? fix_h : fix_w)) {
                // what is left over goes to those that have a weight.
                const float left = n.vertical ? in_h - need_h : in_w - need_w;
                for (const int c : n.children) {
                    auto& k = nodes[c];
                    if (k.weight <= 0) continue;
                    const float to = std::max(0.f, (n.vertical ? k.mh : k.mw) + left * k.weight / weights);
                    auto& side = n.vertical ? k.h : k.w;
                    const float before = std::exchange(side, MATCH);
                    if (n.vertical) MistMeasure(nodes, c, std::max(0.f, in_w - k.m[0] - k.m[2]), fix_w, to, true);
                    else MistMeasure(nodes, c, to, true, std::max(0.f, in_h - k.m[1] - k.m[3]), fix_h);
                    nodes[c].w = n.vertical ? nodes[c].w : before;
                    nodes[c].h = n.vertical ? before : nodes[c].h;
                }
                pass();
            }
            break;
        }
        case 'R':
        case 'F':
            for (const int c : n.children) {
                child(c, in_w, fix_w, in_h, fix_h);
                need_w = std::max(need_w, wide(c));
                need_h = std::max(need_h, high(c));
            }
            if (n.kind == 'R') {
                // one after the other makes it larger.
                n.mw = fix_w ? w : need_w + n.p[0] + n.p[2];
                n.mh = fix_h ? h : need_h + n.p[1] + n.p[3];
                MistPlace(nodes, index, 0, 0, true);
                for (const int c : n.children) {
                    need_w = std::max(need_w, nodes[c].x + nodes[c].mw + nodes[c].m[2] - n.p[0]);
                    need_h = std::max(need_h, nodes[c].y + nodes[c].mh + nodes[c].m[3] - n.p[1]);
                }
            }
            break;
        default: break;
    }
    n.mw = fix_w ? w : std::max(n.min_w, need_w + n.p[0] + n.p[2]);
    n.mh = fix_h ? h : std::max(n.min_h, need_h + n.p[1] + n.p[3]);
    if (n.w == MATCH && !fix_w && (n.kind == 'V' || n.kind == 'B')) n.mw = 0;
    // those that are as large as this one, now that it is known.
    if (!n.children.empty() && n.kind != 'R') {
        for (const int c : n.children) {
            const auto& m = nodes[c].m;
            const bool fill_w = nodes[c].w == MATCH && !fix_w && (n.kind == 'F' || n.vertical);
            const bool fill_h = nodes[c].h == MATCH && !fix_h && (n.kind == 'F' || !n.vertical);
            if (!fill_w && !fill_h) continue;
            const float to_w = n.mw - n.p[0] - n.p[2] - m[0] - m[2], to_h = n.mh - n.p[1] - n.p[3] - m[1] - m[3];
            MistMeasure(nodes, c, fill_w ? std::max(0.f, to_w) : nodes[c].mw, fill_w || nodes[c].w == MATCH, fill_h ? std::max(0.f, to_h) : nodes[c].mh, fill_h || nodes[c].h == MATCH);
        }
    }
}

// where the views in a view are. only once: not those inside of them.
void Launcher::MistPlace(std::vector<MistNode>& nodes, int index, float x, float y, bool once) {
    auto& n = nodes[index];
    n.x = x;
    n.y = y;
    const float l = x + n.p[0], t = y + n.p[1], w = n.mw - n.p[0] - n.p[2], h = n.mh - n.p[1] - n.p[3];
    const auto along = [](char g, float from, float room, float size, float a, float b) {
        return g == 'c' ? from + (room - size - a - b) / 2 + a : g == 'r' || g == 'b' ? from + room - size - b : from + a;
    };
    if (n.kind == 'L') {
        float total = 0, base = 0;
        for (const int c : n.children) {
            const auto& k = nodes[c];
            total += n.vertical ? k.mh + k.m[1] + k.m[3] : k.mw + k.m[0] + k.m[2];
            if (k.kind == 'C') base = std::max(base, MistBase(k) + k.m[1]);
        }
        float at = n.vertical ? along(n.g[1], t, h, total, 0, 0) : along(n.g[0], l, w, total, 0, 0);
        for (const int c : n.children) {
            auto& k = nodes[c];
            if (n.vertical) {
                at += k.m[1];
                const char g = k.lg[0] != '-' ? k.lg[0] : n.g[0];
                MistPlace(nodes, c, along(g, l, w, k.mw, k.m[0], k.m[2]), at, once);
                at += k.mh + k.m[3];
            } else {
                at += k.m[0];
                const char g = k.lg[1] != '-' ? k.lg[1] : n.g[1];
                float to = along(g, t, h, k.mh, k.m[1], k.m[3]);
                // the texts of a line are on one line.
                if (k.kind == 'C' && (g == '-' || g == 't')) to = t + base - MistBase(k);
                MistPlace(nodes, c, at, to, once);
                at += k.mw + k.m[2];
            }
        }
    } else if (n.kind == 'F') {
        for (const int c : n.children) {
            auto& k = nodes[c];
            MistPlace(nodes, c, along(k.lg[0], l, w, k.mw, k.m[0], k.m[2]), along(k.lg[1], t, h, k.mh, k.m[1], k.m[3]), once);
        }
    } else if (n.kind == 'R') {
        const auto other = [&](const std::string& id) -> const MistNode* {
            for (const int c : n.children) if (!id.empty() && nodes[c].id == id) return &nodes[c];
            return nullptr;
        };
        for (const int c : n.children) {
            auto& k = nodes[c];
            const auto has = [&](char a) { return k.align.contains(a); };
            float cx = has('r') ? l + w - k.mw - k.m[2] : has('c') ? l + (w - k.mw) / 2 + k.m[0] : l + k.m[0];
            float cy = has('b') ? t + h - k.mh - k.m[3] : has('c') ? t + (h - k.mh) / 2 + k.m[1] : t + k.m[1];
            if (const auto o = other(k.below)) cy = o->y + o->mh + o->m[3] + k.m[1];
            if (const auto o = other(k.above)) cy = o->y - o->m[1] - k.mh - k.m[3];
            if (const auto o = other(k.after)) cx = o->x + o->mw + o->m[2] + k.m[0];
            k.x = cx;
            k.y = cy;
        }
        // its gravity moves all of them together.
        float top = t + h, end = t;
        for (const int c : n.children) {
            top = std::min(top, nodes[c].y - nodes[c].m[1]);
            end = std::max(end, nodes[c].y + nodes[c].mh + nodes[c].m[3]);
        }
        const float move = n.g[1] == 'c' && end > top ? t + (h - end + top) / 2 - top : 0;
        for (const int c : n.children) {
            auto& k = nodes[c];
            k.y += move;
            if (!once) MistPlace(nodes, c, k.x, k.y, false);
        }
    }
}

// from the top of a text to its line.
auto Launcher::MistBase(const MistNode& n) -> float {
    const auto& f = FindFont(n.font);
    return n.p[1] + n.size * (n.tight ? f.asc : f.top);
}

// under is how light the shape behind it is, or less than 0 for the wallpaper.
auto Launcher::MistColour(const std::string& name, float under, bool text) -> NVGcolor {
    const auto ink = m_mist_tile && !m_widget_render ? m_theme.ink : WallInk();
    const bool dark_ink = ink.r < .5f;
    if (name == "n") return nvgRGBAf(0, 0, 0, 0);
    if (name == "s") return m_theme.box;
    if (name == "i" || name == "k") {
        if (under < 0) return text || name == "i" ? ink : dark_ink ? White() : nvgRGB(20, 18, 24);
        if (text) return under > .55f ? nvgRGB(24, 20, 28) : White();
        return name == "i" ? White() : nvgRGB(24, 20, 28);
    }
    if (name.starts_with('#')) {
        const auto v = std::strtoul(name.c_str() + 1, nullptr, 16);
        auto c = nvgRGBA(v >> 24, v >> 16, v >> 8, v);
        if (text) {
            // a colour too near to what is behind it is moved away from it.
            const float behind = under >= 0 ? under : dark_ink ? .85f : .15f, own = c.r * .3f + c.g * .59f + c.b * .11f;
            if (std::abs(own - behind) < .4f) {
                const float to = behind > .5f ? 0 : 1;
                for (auto* x : {&c.r, &c.g, &c.b}) *x += (to - *x) * .5f;
            }
        }
        return c;
    }
    float tone = std::strtof(name.c_str() + 1, nullptr);
    if (text) {
        // it has to be seen on what is behind it.
        if (under < 0) tone = dark_ink ? std::min(tone, 40.f) : std::max(tone, 70.f);
        else tone = under > .55f ? std::min(tone, 35.f) : std::max(tone, 80.f);
    }
    const float turn = name[0] == 'T' ? 60 : 0, chroma = name[0] == 'Q' ? 16 : name[0] == 'T' ? 24 : 36;
    return theme::Tone(m_theme.hue + turn, chroma, tone);
}

void Launcher::MistBack(const MistNode& n, float& under) {
    const Rect r{n.x, n.y, n.mw, n.mh, 0};
    const auto light = [](const NVGcolor& c) { return c.r * .3f + c.g * .59f + c.b * .11f; };
    const auto stroke = [&](NVGcolor c, float width) {
        nvgStrokeWidth(m_vg, width);
        nvgStrokeColor(m_vg, c);
        nvgStroke(m_vg);
    };
    if (n.back.starts_with("rect:")) {
        std::istringstream in{n.back.substr(5)};
        std::string fill, radius, width, line;
        std::getline(in, fill, ':');
        std::getline(in, radius, ':');
        std::getline(in, width, ':');
        std::getline(in, line, ':');
        auto box = r;
        box.r = std::min(std::strtof(radius.c_str(), nullptr), std::min(r.w, r.h) / 2);
        if (fill != "n") {
            const auto c = MistColour(fill, under, false);
            Fill(box, c);
            if (c.a > .5f) under = light(c);
        }
        if (!line.empty()) {
            const float s = std::strtof(width.c_str(), nullptr);
            nvgBeginPath(m_vg);
            nvgRoundedRect(m_vg, r.x + s / 2, r.y + s / 2, r.w - s, r.h - s, std::max(0.f, box.r - s / 2));
            stroke(MistColour(line, under, true), s);
        }
    } else if (n.back == "win") {
        // the window of an editor.
        Fill({r.x, r.y, r.w, r.h, 10}, theme::Tone(m_theme.hue, 14, 26));
        Fill({r.x + 7, r.y + 20, r.w - 14, r.h - 27, 8}, theme::Tone(m_theme.hue, 10, 14));
        for (int i = 0; i < 3; i++) Fill({r.x + 12 + i * 14, r.y + 6, 9, 9, 4.5f}, theme::Tone(m_theme.hue + i * 60, 40, 74));
        under = .1f;
    } else if (n.back == "sky") {
        // hills under a sun, in place of the picture.
        Fill({r.x, r.y, r.w, r.h, 8}, theme::Tone(m_theme.hue, 34, 46));
        Layer layer{*this};
        nvgIntersectScissor(m_vg, r.x, r.y, r.w, r.h);
        const auto hill = [&](float x, float y, float rx, float ry, NVGcolor c) {
            nvgBeginPath(m_vg);
            nvgEllipse(m_vg, r.x + x * r.w, r.y + y * r.h, rx * r.w, ry * r.h);
            nvgFillColor(m_vg, c);
            nvgFill(m_vg);
        };
        hill(.78f, .34f, .07f, .21f, theme::Tone(m_theme.hue + 60, 44, 84));
        hill(.25f, 1.25f, .5f, .62f, theme::Tone(m_theme.hue, 34, 36));
        hill(.85f, 1.3f, .5f, .62f, theme::Tone(m_theme.hue, 30, 27));
        under = .35f;
    } else if (n.back == "star") {
        const auto c = MistColour("i", under, true);
        for (int i = 0; i < 3; i++) {
            Layer layer{*this};
            nvgTranslate(m_vg, r.x + r.w / 2, r.y + r.h / 2);
            nvgRotate(m_vg, i * NVG_PI / 8 * (i == 2 ? 1.f : 2.f));
            const float s = r.w * (i == 2 ? .27f : .36f);
            nvgBeginPath(m_vg);
            nvgRect(m_vg, -s, -s, s * 2, s * 2);
            stroke(c, 1.2f);
        }
    } else if (n.back == "slant") {
        // two ribbons.
        const auto ribbon = [&](float left, float top, float width, float height, NVGcolor c) {
            const float lean = height * .55f;
            nvgBeginPath(m_vg);
            nvgMoveTo(m_vg, left + lean, top);
            nvgLineTo(m_vg, left + width, top);
            nvgLineTo(m_vg, left + width - lean, top + height);
            nvgLineTo(m_vg, left, top + height);
            nvgClosePath(m_vg);
            nvgFillColor(m_vg, c);
            nvgFill(m_vg);
        };
        ribbon(r.x + r.w * .2f, r.y + r.h * .37f, r.w * .67f, r.h * .12f, MistColour("P70", -1, false));
        ribbon(r.x + r.w * .11f, r.y + r.h * .51f, r.w * .67f, r.h * .125f, MistColour("P70", -1, false));
        under = .6f;
    } else if (n.back == "frame") {
        Fill({r.x + r.w * .13f, r.y + r.h * .2f, r.w * .73f, r.h * .42f, 0}, MistColour("P50", -1, false));
        nvgBeginPath(m_vg);
        nvgRect(m_vg, r.x + r.w * .11f, r.y + r.h * .18f, r.w * .77f, r.h * .46f);
        stroke(MistColour("P90", -1, true), 1.6f);
        under = .4f;
    }
}

void Launcher::MistDraw(std::vector<MistNode>& nodes, int index, float under, float largest) {
    auto& n = nodes[index];
    Layer layer{*this, n.alpha};
    const float cx = n.x + n.mw / 2, cy = n.y + n.mh / 2;
    if (n.turn) {
        nvgTranslate(m_vg, cx, cy);
        nvgRotate(m_vg, n.turn * NVG_PI / 180);
        nvgTranslate(m_vg, -cx, -cy);
    }
    if (!n.back.empty()) MistBack(n, under);
    switch (n.kind) {
        case 'C': {
            const auto& f = FindFont(n.font);
            if (f.handle < 0 || n.colour == "n") break;
            auto c = MistColour(n.colour, under, true);
            // the time itself has the colour that is chosen for the clocks.
            if (n.colour == "i" && under < 0 && n.size >= largest * .6f && n.text.starts_with('%') && n.text.find_first_of("Hkhm") != std::string::npos) {
                const int tint = std::clamp<int>((m_widget_render||(m_detail==7&&m_mist_tile))?m_widget_tint.Get():m_face_colour.Get(), 0, 2);
                if (tint < 2) c = MistColour(tint ? "T85" : "P85", -1, true);
            }
            // the letters are drawn in the size they have on the screen.
            float t[6];
            nvgCurrentTransform(m_vg, t);
            const float scale = std::hypot(t[0], t[1]);
            const float px = n.size * f.tall * scale;
            if (px < 2) break;
            const char side = n.g[0];
            const float width = MistWidth(n), room = n.mw - n.p[0] - n.p[2];
            const float x = n.x + n.p[0] + (side == 'c' ? (room - width) / 2 : side == 'r' ? room - width : 0);
            const float extra = n.mh - n.p[1] - n.p[3] - n.size * (n.tight ? f.asc + f.desc : f.top + f.bottom);
            const float y = n.y + MistBase(n) + (n.g[1] == 'c' ? extra / 2 : n.g[1] == 'b' ? extra : 0);
            nvgTranslate(m_vg, x, y);
            nvgScale(m_vg, f.wide / f.tall / scale, 1 / scale);
            nvgFontFaceId(m_vg, f.handle);
            nvgFontSize(m_vg, px);
            nvgTextLetterSpacing(m_vg, n.spacing * px / f.wide);
            nvgTextAlign(m_vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
            nvgFillColor(m_vg, c);
            nvgText(m_vg, 0, 0, MistText(n).c_str(), nullptr);
            break;
        }
        case 'I': {
            const float s = std::min(n.mw, n.mh);
            if (n.icon == "kisi") {
                Fill({cx - s / 2, cy - s / 2, s, s, s / 2}, m_theme.primary);
                Glyph(glyph::PERSON, cx, cy, s * .66f, m_theme.on_primary);
                break;
            }
            const auto path = n.icon == "pil" ? glyph::BATTERY : n.icon == "ses" ? glyph::VOLUME : n.icon == "kilit" ? glyph::LOCK : n.icon == "tarih" ? glyph::TODAY : glyph::CLOCK;
            Glyph(path, cx, cy, s, MistColour(n.colour, under, true));
            break;
        }
        case 'B': {
            const bool battery = n.id.starts_with("battery");
            const float value = battery ? m_battery / 100.f : m_device.volume;
            Fill({n.x, n.y, n.mw, n.mh, n.mh / 2}, theme::Tone(m_theme.hue, 16, under > .55f ? 85 : 30));
            Fill({n.x, n.y, std::max(n.mh, n.mw * Clamp(value)), n.mh, n.mh / 2}, theme::Tone(m_theme.hue, 36, 70));
            break;
        }
        case 'O': {
            // these were films: here it is one shape, and the minute is how far it goes.
            const float s = n.mw > 0 && n.mh > 0 ? std::min(n.mw, n.mh) : 0, part = (m_data.tm.tm_min + m_data.tm.tm_sec / 60.f) / 60;
            Cookie(cx, cy, s * .5f, 9, .05f, part * 2 * NVG_PI);
            nvgFillColor(m_vg, theme::Tone(m_theme.hue, 30, 32));
            nvgFill(m_vg);
            Cookie(cx, cy, s * .36f, 12, .05f, -part * 2 * NVG_PI);
            nvgFillColor(m_vg, theme::Tone(m_theme.hue + 60, 34, 46));
            nvgFill(m_vg);
            break;
        }
        case 'A': {
            const float s = std::min(n.mw, n.mh) / 2;
            const auto ink = MistColour("i", under, true), accent = MistColour("P80", under, true);
            const auto hand = [&](float turn, float from, float to, float width, NVGcolor c) {
                const float a = turn * 2 * NVG_PI - NVG_PI / 2;
                nvgBeginPath(m_vg);
                nvgMoveTo(m_vg, cx + std::cos(a) * from, cy + std::sin(a) * from);
                nvgLineTo(m_vg, cx + std::cos(a) * to, cy + std::sin(a) * to);
                nvgLineCap(m_vg, NVG_ROUND);
                nvgStrokeWidth(m_vg, width);
                nvgStrokeColor(m_vg, c);
                nvgStroke(m_vg);
            };
            const auto& t = m_data.tm;
            for (int i = 0; i < 12; i++) hand(i / 12.f, s * (i % 3 ? .9f : .8f), s * .96f, s * .03f, ink);
            hand((t.tm_hour % 12 + t.tm_min / 60.f) / 12, 0, s * .5f, s * .12f, ink);
            hand(t.tm_min / 60.f, 0, s * .74f, s * .08f, accent);
            Fill({cx - s * .05f, cy - s * .05f, s * .1f, s * .1f, s * .05f}, m_theme.box);
            break;
        }
        default: break;
    }
    for (const int c : n.children) {
        // what is behind a sibling that fills the frame is under the next ones too.
        MistDraw(nodes, c, under, largest);
        const auto& k = nodes[c];
        if (k.kind == 'O') under = .2f;
        if (n.kind == 'F' && k.back.starts_with("rect:") && k.back[5] != 'n' && k.mw * k.mh > n.mw * n.mh * .6f) {
            const auto colour = MistColour(k.back.substr(5, k.back.find(':', 5) - 5), under, false);
            if (colour.a > .5f) under = colour.r * .3f + colour.g * .59f + colour.b * .11f;
        }
    }
}

// what of a view can be seen, without the room around its letters.
void Launcher::MistInk(std::vector<MistNode>& nodes, int index, Rect& out) {
    const auto& n = nodes[index];
    if (n.alpha <= .01f) return;
    auto seen = Rect{n.x, n.y, n.mw, n.mh};
    bool is = !n.back.empty() || (n.kind != 'L' && n.kind != 'F' && n.kind != 'R' && n.kind != 'V');
    if (n.kind == 'C' && n.back.empty()) {
        const auto& f = FindFont(n.font);
        const bool digits = n.text.starts_with('%') && n.text.find_first_of("EMa") == std::string::npos;
        seen.y = n.y + MistBase(n) - f.cap * n.size;
        seen.h = n.size * (f.cap + (digits ? 0 : .2f));
        is = n.colour != "n";
        // of a wide view only the text.
        const float width = MistWidth(n), space = n.mw - n.p[0] - n.p[2];
        seen.x = n.x + n.p[0] + (n.g[0] == 'c' ? (space - width) / 2 : n.g[0] == 'r' ? space - width : 0);
        seen.w = width;
    }
    if (is && seen.w > 0 && seen.h > 0) {
        if (std::fmod(std::abs(n.turn), 180.f) > 45) {
            const float cx = n.x + n.mw / 2, cy = n.y + n.mh / 2;
            seen = {cx - seen.h / 2, cy - seen.w / 2, seen.h, seen.w};
        }
        if (out.w <= 0) {
            out = seen;
        } else {
            const float r = std::max(out.x + out.w, seen.x + seen.w), b = std::max(out.y + out.h, seen.y + seen.h);
            out.x = std::min(out.x, seen.x);
            out.y = std::min(out.y, seen.y);
            out.w = r - out.x;
            out.h = b - out.y;
        }
    }
    if (std::fmod(std::abs(n.turn), 180.f) > 45 && !n.children.empty()) {
        // turned with all that is in it.
        const float cx = n.x + n.mw / 2, cy = n.y + n.mh / 2;
        const Rect turned{cx - n.mh / 2, cy - n.mw / 2, n.mh, n.mw};
        const float r = std::max(out.x + out.w, turned.x + turned.w), b = std::max(out.y + out.h, turned.y + turned.h);
        if (out.w <= 0) out = turned;
        else out = {std::min(out.x, turned.x), std::min(out.y, turned.y), r - std::min(out.x, turned.x), b - std::min(out.y, turned.y)};
        return;
    }
    for (const int c : n.children) MistInk(nodes, c, out);
}

// one of the clocks, as large as it fits. on the lock screen those that begin
// at the left side stay there.
void Launcher::DrawMist(int index, const Rect& room, float most, bool side) {
    LoadMist();
    if (index < 0 || index >= int(m_mist.size()) || m_mist[index].nodes.empty()) return;
    auto& nodes = m_mist[index].nodes;
    MistMeasure(nodes, 0, PHONE_W, true, PHONE_H, false);
    MistPlace(nodes, 0, 0, 0, false);
    Rect ink;
    MistInk(nodes, 0, ink);
    if (ink.w <= 0 || ink.h <= 0) return;
    float largest = 0;
    for (const auto& n : nodes) if (n.kind == 'C') largest = std::max(largest, n.size);

    const float s = std::min({room.w / ink.w, room.h / ink.h, most});
    const bool dial = std::ranges::any_of(nodes, [](const auto& n) { return n.kind == 'A'; });
    const bool left = side && !dial && ink.x + ink.w / 2 < PHONE_W * .4f;
    const float x = left ? 90 : room.x + (room.w - ink.w * s) / 2, y = room.y + (room.h - ink.h * s) / 2;
    Layer layer{*this};
    nvgTranslate(m_vg, x, y);
    nvgScale(m_vg, s, s);
    nvgTranslate(m_vg, -ink.x, -ink.y);
    MistDraw(nodes, 0, -1, largest);
}

auto Launcher::MistName(int index) -> const char* {
    LoadMist();
    return index >= 0 && index < int(m_mist.size()) ? m_mist[index].name.c_str() : "";
}

// one of all the clocks in the settings, small.
void Launcher::DrawClockTile(int clock, const char* name, const Rect& r, bool on) {
    if(!m_widget_render) Fill(r, on ? m_theme.primary_box : m_theme.high);
    {
        Layer layer{*this};
        nvgIntersectScissor(m_vg, r.x, r.y, r.w, r.h);
        const Rect room{r.x + 12, r.y + 12, r.w - 24, r.h - (m_widget_render?24:46)};
        if(m_widget_render){
            const float sx=.88f+.12f*m_widget_width.Get();
            nvgTranslate(m_vg,r.x+r.w/2,0);nvgScale(m_vg,sx,1);nvgTranslate(m_vg,-r.x-r.w/2,0);
        }
        m_mist_tile = true;
        if(clock<0){
            Glyph(glyph::CLOCK,room.x+room.w*.24f,room.y+room.h/2,42,m_theme.primary);
            Text(room.x+room.w*.68f,room.y+room.h/2,24,m_theme.ink,TimeText(m_data.tm),NVG_ALIGN_CENTER|NVG_ALIGN_MIDDLE);
        }else if (clock < CLOCKS) {
            // the part of the screen that each of them fills.
            static constexpr float parts[CLOCKS][4]{{390, 70, 500, 450}, {280, 140, 720, 320}, {60, 90, 420, 430}, {60, 80, 500, 220}, {360, 30, 560, 510},
                {420, 40, 440, 500}, {420, 40, 440, 500}, {70, 90, 640, 400}, {80, 100, 600, 370}};
            const auto& p = parts[clock];
            const float s = std::min(room.w / p[2], room.h / p[3])*(m_widget_render?(clock==1?.79f:.87f):1.f);
            nvgTranslate(m_vg, room.x + room.w / 2, room.y + room.h / 2 + (m_widget_render&&clock==1?room.h*.05f:0.f));
            nvgScale(m_vg, s, s);
            nvgTranslate(m_vg, -p[0] - p[2] / 2, -p[1] - p[3] / 2);
            DrawClock(clock);
        } else {
            DrawMist(clock - CLOCKS, room, m_widget_render?6.f:2.4f, false);
        }
        m_mist_tile = false;
    }
    if(m_widget_render)return;
    Text(r.x + r.w / 2, r.y + r.h - 18, SMALL, on ? m_theme.on_primary_box : m_theme.soft, name, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, r.w - 16);
    if (!on) return;
    nvgBeginPath(m_vg);
    nvgRoundedRect(m_vg, r.x + 2, r.y + 2, r.w - 4, r.h - 4, r.r - 2);
    nvgStrokeWidth(m_vg, 4);
    nvgStrokeColor(m_vg, m_theme.primary);
    nvgStroke(m_vg);
}
