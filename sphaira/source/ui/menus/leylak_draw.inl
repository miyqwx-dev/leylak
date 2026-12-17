// the drawing of the launcher, included by leylak.cpp inside its namespace.

// ---------------------------------------------------------------- primitives

void Launcher::Fill(const Rect& r, NVGcolor c) {
    nvgBeginPath(m_vg);
    nvgRoundedRect(m_vg, r.x, r.y, r.w, r.h, std::min({r.r, r.w / 2, r.h / 2}));
    nvgFillColor(m_vg, c);
    nvgFill(m_vg);
}

void Launcher::Fill(const Rect& r, const NVGpaint& p) {
    nvgBeginPath(m_vg);
    nvgRoundedRect(m_vg, r.x, r.y, r.w, r.h, std::min({r.r, r.w / 2, r.h / 2}));
    nvgFillPaint(m_vg, p);
    nvgFill(m_vg);
}

// the path of the round shapes of material 3, with soft bumps.
void Launcher::Cookie(float cx, float cy, float radius, int sides, float depth, float turn) {
    constexpr int points = 144;
    nvgBeginPath(m_vg);
    for (int i = 0; i < points; i++) {
        const float a = i * 2 * NVG_PI / points;
        const float r = radius * (1 + depth * std::cos(a * sides)) / (1 + depth);
        const float x = cx + r * std::cos(a + turn), y = cy + r * std::sin(a + turn);
        if (i) nvgLineTo(m_vg, x, y);
        else nvgMoveTo(m_vg, x, y);
    }
    nvgClosePath(m_vg);
}

// the path of an icon, in the shape that is chosen.
void Launcher::IconShape(const Rect& r) {
    const float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    switch (m_shape.Get()) {
        case 3: Cookie(cx, cy, r.w * .555f, 4, .09f, NVG_PI / 4); break;
        case 4: Cookie(cx, cy, r.w * .52f, 9, .045f, -NVG_PI / 2); break;
        case 5:
            nvgBeginPath(m_vg);
            nvgRoundedRectVarying(m_vg, r.x, r.y, r.w, r.h, r.w / 2, r.w / 2, r.w * .18f, r.w * .18f);
            break;
        default:
            nvgBeginPath(m_vg);
            nvgRoundedRect(m_vg, r.x, r.y, r.w, r.h, std::min(r.r, r.w / 2));
            break;
    }
}

// draws the path of an svg. the sub paths that run against the first are holes.
void Launcher::Glyph(const char* path, float cx, float cy, float size, NVGcolor c) {
    struct Segment { float p[6]; bool curve; };
    struct Shape { float x, y; std::vector<Segment> segments; float area; };
    // the material symbols are on a grid of 960, from the bottom up.
    const bool symbol = std::strtof(path + 1, nullptr) > 24;
    static std::unordered_map<const char*, std::vector<Shape>> cache;

    auto& shapes = cache[path];
    if (shapes.empty()) {
        const char* s = path;
        char command = 0;
        float x = 0, y = 0, x2 = 0, y2 = 0, qx2 = 0, qy2 = 0;
        const auto skip = [&] { while (*s == ' ' || *s == ',') s++; };
        const auto number = [&] {
            skip();
            char* end;
            const float v = std::strtof(s, &end);
            s = end == s ? s + 1 : end;
            return v;
        };
        const auto add = [&](Segment segment, float to_x, float to_y) {
            auto& shape = shapes.back();
            shape.segments.emplace_back(segment);
            shape.area += x * to_y - to_x * y;
            x = to_x;
            y = to_y;
        };
        while (skip(), *s) {
            if (std::isalpha(static_cast<unsigned char>(*s))) command = *s++;
            const bool relative = std::islower(static_cast<unsigned char>(command));
            const float ox = relative ? x : 0, oy = relative ? y : 0;
            const char last = command;
            switch (std::toupper(static_cast<unsigned char>(command))) {
                case 'M': {
                    x = ox + number();
                    y = oy + number();
                    shapes.push_back({x, y, {}, 0});
                    command = relative ? 'l' : 'L';
                    break;
                }
                case 'L': { const float a = ox + number(), b = oy + number(); add({{a, b}, false}, a, b); break; }
                case 'H': { const float a = ox + number(); add({{a, y}, false}, a, y); break; }
                case 'V': { const float b = oy + number(); add({{x, b}, false}, x, b); break; }
                case 'C':
                case 'S': {
                    float p[6]{2 * x - x2, 2 * y - y2};
                    for (int i = std::toupper(last) == 'S' ? 2 : 0; i < 6; i += 2) {
                        p[i] = ox + number();
                        p[i + 1] = oy + number();
                    }
                    const float a = p[2], b = p[3];
                    add({{p[0], p[1], p[2], p[3], p[4], p[5]}, true}, p[4], p[5]);
                    x2 = a;
                    y2 = b;
                    continue;
                }
                case 'Q':
                case 'T': {
                    // a curve with one point, which a t mirrors from the last.
                    float qx = 2 * x - qx2, qy = 2 * y - qy2;
                    if (std::toupper(last) == 'Q') {
                        qx = ox + number();
                        qy = oy + number();
                    }
                    const float a = ox + number(), b = oy + number();
                    add({{x + (qx - x) * 2 / 3, y + (qy - y) * 2 / 3, a + (qx - a) * 2 / 3, b + (qy - b) * 2 / 3, a, b}, true}, a, b);
                    qx2 = qx;
                    qy2 = qy;
                    x2 = x;
                    y2 = y;
                    continue;
                }
                case 'Z': {
                    auto& shape = shapes.back();
                    shape.area += x * shape.y - shape.x * y;
                    x = shape.x;
                    y = shape.y;
                    break;
                }
                default: s++; break;
            }
            x2 = qx2 = x;
            y2 = qy2 = y;
        }
    }

    Layer layer{*this};
    const float grid = symbol ? 960 : 24;
    nvgTranslate(m_vg, cx - size / 2, cy + (symbol ? size / 2 : -size / 2));
    nvgScale(m_vg, size / grid, size / grid);
    nvgBeginPath(m_vg);
    for (const auto& shape : shapes) {
        nvgMoveTo(m_vg, shape.x, shape.y);
        for (const auto& g : shape.segments) {
            if (g.curve) nvgBezierTo(m_vg, g.p[0], g.p[1], g.p[2], g.p[3], g.p[4], g.p[5]);
            else nvgLineTo(m_vg, g.p[0], g.p[1]);
        }
        nvgClosePath(m_vg);
        nvgPathWinding(m_vg, (shape.area < 0) == (shapes.front().area < 0) ? NVG_SOLID : NVG_HOLE);
    }
    nvgFillColor(m_vg, c);
    nvgFill(m_vg);
}

// the size of the letters goes in steps while something zooms: every size is
// drawn into the font atlas, which would fill up in a single animation.
void Launcher::Text(float x, float y, float size, NVGcolor c, const std::string& in, int align, float max_width) {
    if (in.empty()) return;
    const auto text = Tr(in);
    float t[6], px, py;
    nvgCurrentTransform(m_vg, t);
    const float scale = std::hypot(t[0], t[1]) / m_base_scale;
    if (scale < .05f) return;
    const float step = (m_mist_tile ? scale : std::max(.25f, std::round(scale * 4) / 4)) * m_base_scale;
    nvgTransformPoint(&px, &py, t, x, y);

    nvgSave(m_vg);
    nvgResetTransform(m_vg);
    nvgTransform(m_vg, step, 0, 0, step, px, py);
    nvgFontSize(m_vg, size);
    nvgTextAlign(m_vg, align);
    nvgFillColor(m_vg, c);

    const std::string* shown = &text;
    if (max_width > 0) {
        const auto key = text + '\x01' + std::to_string(int(size)) + '|' + std::to_string(int(max_width));
        auto it = m_fitted.find(key);
        if (it == m_fitted.end()) {
            const auto width = [this](const std::string& s) {
                float bounds[4];
                nvgTextBounds(m_vg, 0, 0, s.c_str(), nullptr, bounds);
                return bounds[2] - bounds[0];
            };
            auto fitted = text;
            if (width(fitted) > max_width) {
                do {
                    // a whole utf-8 letter.
                    while (!fitted.empty() && (fitted.back() & 0xC0) == 0x80) fitted.pop_back();
                    if (!fitted.empty()) fitted.pop_back();
                } while (!fitted.empty() && width(fitted + "…") > max_width);
                while (!fitted.empty() && fitted.back() == ' ') fitted.pop_back();
                fitted += "…";
            }
            if (m_fitted.size() > 600) m_fitted.clear();
            it = m_fitted.emplace(key, fitted).first;
        }
        shown = &it->second;
    }
    nvgText(m_vg, 0, 0, shown->c_str(), nullptr);
    nvgRestore(m_vg);
}

void Launcher::Label(const std::string& text, float cx, float y, float width, NVGcolor c) {
    Text(cx, y, 22, c, text, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, width);
}

void Launcher::Icon(const std::string& id, const Rect& r) {
    if(id==FILES || id==SETTINGS){
        Layer icon{*this};
        IconShape(r);nvgFillColor(m_vg,id==FILES?nvgRGB(239,245,255):nvgRGB(225,233,245));nvgFill(m_vg);
        nvgTranslate(m_vg,r.x,r.y);nvgScale(m_vg,r.w/100.f,r.h/100.f);
        if(id==FILES){
            Fill({17,26,31,28,6},nvgRGB(42,91,186));
            Fill({17,32,66,43,6},nvgRGB(42,91,186));
            Fill({25,36,50,27,3},nvgRGB(250,251,255));
            Fill({17,41,66,35,6},nvgRGB(67,139,247));
            Fill({30,41,13,4,2},nvgRGB(249,191,49));
            Fill({43,41,13,4,2},nvgRGB(241,92,80));
            Fill({56,41,13,4,2},nvgRGB(56,177,112));
        }else{
            const auto slate=nvgRGB(69,89,119);
            nvgTranslate(m_vg,50,50);
            for(int k=0;k<8;k++){
                nvgRotate(m_vg,NVG_PI/4);Fill({-7,-34,14,17,3.5f},slate);
            }
            Fill({-27,-27,54,54,27},slate);
            Fill({-16,-16,32,32,16},nvgRGB(225,233,245));
            Fill({-11,-11,22,22,11},nvgRGB(64,137,237));
        }
        return;
    }
    const auto e = Find(id);
    if (!e) return;
    m_menu.LoadIcon(m_vg, *e);
    const bool waits = e->image <= 0 && e->icon_size && e->icon_offset;
    IconShape(r);
    if (waits) {
        nvgFillColor(m_vg, m_theme.highest);
        nvgFill(m_vg);
        return;
    }
    const auto thumb=m_small_icons.find(id);
    const int image=r.w<=64 && thumb!=m_small_icons.end() && thumb->second>0 ? thumb->second :
        e->image>0?e->image:App::GetDefaultImage();
    // the bumps of the cookie go over the side of the icon.
    const float over = m_shape.Get() == 4 ? r.w * .025f : 0;
    nvgFillPaint(m_vg, nvgImagePattern(m_vg, r.x - over, r.y - over, r.w + over * 2, r.h + over * 2, 0, image, 1));
    nvgFill(m_vg);
    if (platform::ShowsAbiWarning && App::GetApp()->m_show_abi_warning.Get() && e->HasAbiWarning() && r.w > 60) {
        gfx::drawWarning(m_vg, r.x + r.w - 20, r.y - 4, 24);
    }
}

// where the controller is. it glides from one item to the next.
void Launcher::Ring(const Rect& r) {
    if (!m_pad) return;
    const Rect to{r.x - 6, r.y - 6, r.w + 12, r.h + 12, r.r + 6};
    if (!m_ring_valid) {
        m_ring = to;
        m_ring_valid = true;
    }
    const float f = 1 - std::exp(-24 * m_dt);
    m_ring = {Lerp(m_ring.x, to.x, f), Lerp(m_ring.y, to.y, f), Lerp(m_ring.w, to.w, f), Lerp(m_ring.h, to.h, f), Lerp(m_ring.r, to.r, f)};
    if (std::abs(m_ring.x - to.x) + std::abs(m_ring.y - to.y) + std::abs(m_ring.w - to.w) > .5f) {
        App::GetApp()->m_active_frame = true;
    }
    nvgBeginPath(m_vg);
    nvgRoundedRect(m_vg, m_ring.x, m_ring.y, m_ring.w, m_ring.h, std::min({m_ring.r, m_ring.w / 2, m_ring.h / 2}));
    nvgStrokeWidth(m_vg, 3.5f);
    nvgStrokeColor(m_vg, m_theme.primary);
    nvgStroke(m_vg);
}

// the slider of material 3: a thin handle between the two parts of the track.
void Launcher::DrawSlider(const Rect& r, float value, const char* icon, NVGcolor track, bool available) {
    Layer layer{*this, available ? 1 : .4f};
    const float at = r.x + 4 + (r.w - 8) * Clamp(value), radius = std::min(r.r, r.h / 2);
    const auto part = [&](float from, float to, bool left, NVGcolor c) {
        if (to - from < 3) return;
        const float outer = std::min(radius, (to - from) / 2), inner = std::min(4.f, outer);
        const float l = left ? outer : inner, e = left ? inner : outer;
        nvgBeginPath(m_vg);
        nvgRoundedRectVarying(m_vg, from, r.y, to - from, r.h, l, e, e, l);
        nvgFillColor(m_vg, c);
        nvgFill(m_vg);
    };
    part(r.x, at - 8, true, m_theme.primary);
    part(at + 8, r.x + r.w, false, track);
    Fill({at - 2.5f, r.y - 6, 5, r.h + 12, 2.5f}, m_theme.primary);
    if (!icon) return;
    const bool over = at > r.x + r.w - 60;
    Glyph(icon, over ? at - 38 : r.x + r.w - 31, r.y + r.h / 2, 31, over ? m_theme.on_primary : m_theme.ink);
}

// lilac, green, blue, coral, and yellow which no wallpaper has.
static constexpr float HUES[]{312, 148, 262, 32, 88};

void Launcher::UpdateTheme() {
    const bool night = m_night.Get();
    const int wall = std::clamp<int>(m_wall.Get(), 0, 3), colour = std::clamp<int>(m_colour.Get(), 0, 5);
    LoadWall();
    const float hue = colour ? HUES[colour - 1] : OwnWall() ? m_wall_hue : HUES[wall];
    if (m_theme.hue != hue || m_theme.night != night || m_contrast.Get() || m_last_contrast!=m_contrast.Get()) m_theme = theme::MakeScheme(hue, night);
    m_last_contrast=m_contrast.Get();
    if(m_contrast.Get()) {
        const auto edge=night?White():nvgRGB(0,0,0);
        m_theme.ink=nvgLerpRGBA(m_theme.ink,edge,.44f*m_contrast.Get());
        m_theme.soft=nvgLerpRGBA(m_theme.soft,edge,.32f*m_contrast.Get());
    }
    for (int i = 0; i < 4; i++) {
        if (m_wall_theme[i].hue != HUES[i] || m_wall_theme[i].night != night) m_wall_theme[i] = theme::MakeScheme(HUES[i], night);
    }
}

// flat shapes in the tones of one colour.
void Launcher::DrawWallpaper(int id, const Rect& r, bool night) {
    id = std::clamp(id, 0, 3);
    const auto tone = [&](float dark, float light, float chroma = 24, float turn = 0) { return theme::Tone(HUES[id] + turn, chroma, night ? dark : light); };
    Fill(r, nvgLinearGradient(m_vg, r.x, r.y, r.x + r.w * .5f, r.y + r.h, tone(13, 92, 16), tone(8, 86, 16)));

    Layer layer{*this};
    nvgIntersectScissor(m_vg, r.x, r.y, r.w, r.h);
    nvgTranslate(m_vg, r.x, r.y);
    nvgScale(m_vg, r.w / W, r.h / H);
    const auto paint = [&](NVGcolor c) {
        nvgFillColor(m_vg, c);
        nvgFill(m_vg);
    };
    const auto hill = [&](float x, float y, float rx, float ry) {
        nvgBeginPath(m_vg);
        nvgEllipse(m_vg, x, y, rx, ry);
    };
    switch (id) {
        case 0:
            // the four petals of a lilac.
            Cookie(1060, 150, 330, 4, .2f, NVG_PI / 4); paint(tone(20, 84));
            Cookie(1060, 150, 120, 9, .06f); paint(tone(30, 76, 30));
            Cookie(170, 640, 380, 4, .2f, .2f); paint(tone(17, 87, 22, 22));
            Cookie(170, 640, 130, 9, .06f); paint(tone(28, 78, 30, 22));
            Cookie(640, 420, 110, 4, .2f, .5f); paint(tone(15, 89, 18));
            break;
        case 1:
            // hills with a sun.
            Cookie(930, 210, 170, 12, .05f); paint(tone(30, 78, 30, -50));
            hill(250, 820, 720, 430); paint(tone(16, 86));
            hill(1120, 880, 700, 430); paint(tone(21, 80));
            hill(560, 960, 640, 360); paint(tone(26, 74, 28));
            break;
        case 2:
            Cookie(1010, 130, 80, 12, .05f); paint(tone(32, 78, 26));
            // waves.
            for (int i = 0; i < 4; i++) {
                const float y = 250 + i * 130;
                nvgBeginPath(m_vg);
                nvgMoveTo(m_vg, 0, y + 46 * std::sin(i * 1.7f));
                for (int x = 16; x <= 1280; x += 16) nvgLineTo(m_vg, x, y + 46 * std::sin(x * .0058f + i * 1.7f));
                nvgLineTo(m_vg, 1280, 760);
                nvgLineTo(m_vg, 0, 760);
                nvgClosePath(m_vg);
                paint(tone(13 + i * 4.5f, 88 - i * 5, 26, -i * 8.f));
            }
            break;
        default:
            // pebbles.
            Cookie(1130, 600, 400, 8, .05f); paint(tone(19, 85));
            Cookie(160, 90, 300, 7, .07f, .3f); paint(tone(22, 81, 26, 40));
            Cookie(760, 60, 190, 12, .045f); paint(tone(16, 88, 20));
            Cookie(420, 650, 230, 4, .1f, .5f); paint(tone(28, 76, 30));
            break;
    }
}

// ---------------------------------------------------------------- home

// how the icons come back when the screen is unlocked.
auto Launcher::Cascade(const Rect& box, bool dock) -> Motion {
    const int type = std::clamp<int>(m_casc.Get(), 0, 7) - 1;
    const float elapsed = float(m_now - m_cascade) * 1000 / LockSpeed();
    if (type == 6 || elapsed > 1300) return {};

    const float cx = box.x + box.w / 2, cy = box.y + box.h / 2, dx = cx - W / 2, dy = cy - H / 2;
    const float far = std::hypot(dx, dy) / (W / 2);
    Motion a, b;
    float at = 1, delay, time;
    const float* ease;
    static constexpr float ios[]{.2f, .9f, .25f, 1.06f}, oneui[]{.2f, .88f, .26f, 1}, coloros[]{.16f, .9f, .24f, 1};
    static constexpr float miui[]{.22f, .84f, .28f, 1}, miui11[]{.2f, .85f, .25f, 1}, drop[]{.22f, .78f, .28f, 1};
    switch (type) {
        case 1:
            a = dock ? Motion{0, 56, .88f, 0} : Motion{dx * .18f, 22 + dy * .14f, .8f, 0};
            b = dock ? Motion{0, -2, 1.02f, 1} : Motion{0, 0, 1.03f, 1};
            at = .72f; delay = dock ? 90 : far * 75; time = dock ? 600 : 620; ease = oneui;
            break;
        case 2:
            a = dock ? Motion{0, 48, .92f, 0} : Motion{dx * .12f, 28 + dy * .08f, .86f, 0};
            b = dock ? Motion{} : Motion{0, -1, 1.01f, 1};
            at = dock ? 1 : .72f; delay = dock ? 95 : far * 65; time = dock ? 520 : 540; ease = coloros;
            break;
        case 3:
            a = {0, 0, .45f, 0}; b = {0, 0, 1.04f, 1};
            at = .72f; delay = far * 85; time = 720; ease = miui;
            break;
        case 4:
            a = {0, 32, 1.28f, 0}; b = {0, -2, .985f, 1};
            at = .74f; delay = box.y / H * 180 + box.x / W * 65; time = 540; ease = miui11;
            break;
        case 5:
            a = {0, -115, .84f, 0}; b = {0, 9, 1.02f, 1};
            at = .72f; delay = box.y / H * 260 + box.x / W * 75; time = 600; ease = drop;
            break;
        case -1:
            // up, the lower rows first.
            a = {dx * .05f, dock ? 70.f : 60 + dy * .1f, .9f, 0};
            delay = (1 - box.y / H) * 110; time = 620; ease = EASE_OUT;
            break;
        default:
            a = dock ? Motion{0, 90, 1.1f, 0} : Motion{dx * .65f, dy * .65f, 1.55f, 0};
            delay = dock ? 110 : far * 85; time = 580; ease = ios;
            break;
    }
    const float p = Bezier(ease, (elapsed - delay) / time);
    const auto mix = [](const Motion& m, const Motion& n, float t) {
        return Motion{Lerp(m.x, n.x, t), Lerp(m.y, n.y, t), Lerp(m.scale, n.scale, t), Clamp(Lerp(m.alpha, n.alpha, t))};
    };
    return p < at || at >= 1 ? mix(a, b, p / at) : mix(b, {}, (p - at) / (1 - at));
}

void Launcher::DrawCell(const Cell& cell) {
    const auto motion = Cascade(cell.box, cell.dock);
    if (motion.alpha <= .004f) return;
    const bool held = m_carry.lifted && m_carry.key == cell.key;
    if (held && m_carry.active) {
        // its place, while it is in the hand.
        auto c = m_theme.primary;
        c.a = .22f;
        const auto& i = cell.icon;
        Fill({i.x + 5, i.y + 5, i.w - 10, i.h - 10, std::min(i.r, i.w / 2)}, c);
        return;
    }
    const auto shift = m_shift.find(cell.key);
    Layer moved{*this};
    if (shift != m_shift.end()) nvgTranslate(m_vg, shift->second.x, shift->second.y);
    const float press = m_hold >= 0 && cell.key == m_focus && m_drawer.to <= 0 ? Clamp((m_now - m_hold - .1) / .35) : 0;
    const bool picked = m_selected.contains(cell.key);
    const float scale = (1 + .1f * (held ? 1 : press)) * motion.scale * Bounce(cell.item.id) * (picked ? .9f : 1);

    Layer layer{*this, motion.alpha};
    const float cx = cell.icon.x + cell.icon.w / 2, cy = cell.icon.y + cell.icon.h / 2;
    nvgTranslate(m_vg, cx + motion.x, cy + motion.y);
    nvgScale(m_vg, scale, scale);
    nvgTranslate(m_vg, -cx, -cy);

    const auto& r = cell.icon;
    if (m_carry.active && m_carry.into == cell.key) {
        // lets go here: it becomes a folder.
        auto c = m_theme.primary;
        c.a = .55f;
        Fill({r.x - 12, r.y - 12, r.w + 24, r.h + 24, std::min(r.r + 12, (r.w + 24) / 2)}, c);
    }
    DrawItem(cell);

    if (!cell.dock && cell.item.kind != Kind::Clock && !m_labels.Get()) {
        const auto name = cell.item.kind == Kind::App ? Name(cell.item.id) : m_folders[cell.item.id].name;
        if (OwnWall()) {
            auto shade = m_wall_light > .62f ? White() : nvgRGB(0, 0, 0);
            shade.a = .55f;
            Label(name, cx + 1, r.y + r.h + 24.5f, cell.box.w - 8, shade);
        }
        Label(name, cx, r.y + r.h + 23, cell.box.w - 8, WallInk());
    }

    const float e = m_edit_tween.Get(m_now);
    if (e > .01f && cell.item.kind != Kind::Clock) {
        const float x = r.x + r.w - 8, y = r.y + 8, size = 17 * e;
        Fill({x - size, y - size, size * 2, size * 2, size}, picked ? m_theme.primary : m_theme.highest);
        if (picked) Glyph(glyph::DONE, x, y, size * 1.4f, m_theme.on_primary);
        if (cell.item.kind == Kind::Folder && !m_carry.active) {
            // pulling its corner changes its size.
            const auto h = SizeHandle(cell);
            const float hx = h.x + h.w / 2, hy = h.y + h.h / 2, s = 19 * e;
            Fill({hx - s, hy - s, s * 2, s * 2, s}, m_theme.primary);
            Glyph(glyph::RESIZE, hx, hy, s * 1.2f, m_theme.on_primary);
        }
    }
}

// the icon of an app, a folder or the clock.
void Launcher::DrawItem(const Cell& cell) {
    const auto& r = cell.icon;
    if (cell.item.kind == Kind::App) {
        Icon(cell.item.id, r);
    } else if (cell.item.kind == Kind::Folder) {
        Fill(r, m_theme.second_box);
        const auto& folder = m_folders[cell.item.id];
        const auto icons = FolderIcons(cell);
        const bool more = icons.size() < folder.apps.size() && folder.w * folder.h > 1;
        for(size_t i=0;i+more<icons.size();i++){
            const auto& q=icons[i];
            if(icons.size()==2)Fill({q.x-2,q.y-2,q.w+4,q.h+4,q.r+2},m_theme.second_box);
            Icon(folder.apps[i],q);
        }
        if (more) {
            const auto& b = icons.back();
            Fill({b.x, b.y, b.w, b.h, b.w / 2}, m_theme.second_box);
            Text(b.x + b.w / 2, b.y + b.h / 2, b.w * .4f, m_theme.on_second_box, "+" + std::to_string(folder.apps.size() - icons.size() + 1), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        }
    } else {
        WidgetDraw(r);
    }
}

void Launcher::WidgetDraw(const Rect& r){
    const int clock=m_widget_clock.Get();
    if(clock>=0){
        LoadMist();
        if(clock<CLOCKS+int(m_mist.size())){
            m_widget_render=true;
            DrawClockTile(clock,"",r,false);
            m_widget_render=false;
            return;
        }
    }
        const float size = r.h / 2 - 22, x = r.x + r.h / 2, y = r.y + r.h / 2;
        Cookie(x, y, size, 12, .045f);
        nvgFillColor(m_vg, m_theme.primary);
        nvgFill(m_vg);
        const auto hand = [&](float turn, float length, float width, NVGcolor c) {
            const float a = turn * 2 * NVG_PI - NVG_PI / 2;
            nvgBeginPath(m_vg);
            nvgMoveTo(m_vg, x, y);
            nvgLineTo(m_vg, x + std::cos(a) * length, y + std::sin(a) * length);
            nvgLineCap(m_vg, NVG_ROUND);
            nvgStrokeWidth(m_vg, width);
            nvgStrokeColor(m_vg, c);
            nvgStroke(m_vg);
        };
        hand((m_data.tm.tm_hour % 12 + m_data.tm.tm_min / 60.f) / 12, size * .46f, 15, m_theme.on_primary);
        hand(m_data.tm.tm_min / 60.f, size * .7f, 9, m_theme.primary_box);
        const float left = r.x + r.h + 2, width = r.x + r.w - left - 22;
        constexpr int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
        Text(left + width / 2, y - 16, std::min(130.f, width / 2.55f), WallInk(), TimeText(m_data.tm), align);
        Text(left + width / 2, y + 58, 26, WallInk(), DateText(m_data.tm), align, width + 16);
}

void Launcher::DrawHome() {
    struct Away { float scale, alpha; };
    static constexpr Away aways[]{{.94f, .45f}, {1.1f, .35f}, {.93f, .6f}, {.94f, .55f}, {.92f, .4f}, {1.18f, 0}};
    const auto& to = aways[std::clamp<int>(m_anim.Get(), Pixel, Miui11)];
    const float away = m_away.Get(m_now), drawer = m_drawer.Get(m_now), edit = m_edit_tween.Get(m_now);
    float scale = (1 - drawer * .07f) * Lerp(1, to.scale, away), alpha = (1 - drawer) * Lerp(1, to.alpha, away);
    if (m_locked) {
        alpha = 0;
    } else if (m_lock_cover) {
        // it makes room for the lock screen that comes down.
        if (!LockWipes()) alpha *= Clamp(m_lock.Get(m_now) * 2.6f - 1.6f);
    } else if (m_casc.Get() == 7) {
        const float p = m_lock.Get(m_now);
        scale *= Lerp(1.1f, 1, p);
        alpha *= p;
    }
    if (alpha <= .004f) return;

    const bool focused = m_pad && !m_carry.active && m_current.empty() && m_folder.empty() && m_drawer.to <= 0 && m_panel.to <= 0
        && m_now - m_cascade > .7 * LockSpeed() && std::abs(m_scroll - m_page) < .02f;
    const auto focus = focused ? FindCell(m_focus) : nullptr;

    Layer layer{*this, alpha};
    nvgTranslate(m_vg, W / 2, H / 2);
    nvgScale(m_vg, scale, scale);
    nvgTranslate(m_vg, -W / 2, -H / 2);

    for (int page = 0; page < m_page_count; page++) {
        const float offset = page - m_scroll;
        if (std::abs(offset) >= 1) continue;
        Layer inner{*this};
        const float s = Lerp(1, EDIT_SCALE, edit);
        nvgTranslate(m_vg, offset * W + W / 2, Lerp(PAGE_Y, EDIT_Y, edit));
        nvgScale(m_vg, s, s);
        nvgTranslate(m_vg, -W / 2, -PAGE_Y);
        for (const auto& cell : m_cells) if (!cell.dock && cell.page == page) DrawCell(cell);
        if (focus && !focus->dock && focus->page == page) Ring(focus->icon);
    }

    const float age=float(m_now-m_page_motion);
    const float dots=m_page_count>1?Clamp((.54f-age)/.22f):0.f;
    if(!m_edit && dots>0){
        Layer indicator{*this,dots};
        const float pitch=std::min(18.f,960.f/m_page_count);
        for(int i=0;i<m_page_count;i++){
            const float weight=Clamp(1.f-std::abs(i-m_scroll));
            auto color=WallInk();color.a=.38f+.62f*weight;
            nvgBeginPath(m_vg);
            nvgCircle(m_vg,W/2+(i-(m_page_count-1)*.5f)*pitch,530,3.5f+weight);
            nvgFillColor(m_vg,color);nvgFill(m_vg);
        }
    }else if(!m_drawer_mode.Get()&&!m_edit){
        Layer chevron{*this,Clamp((age-.54f)*8)};
        nvgBeginPath(m_vg);nvgMoveTo(m_vg,W/2-11,534);
        nvgLineTo(m_vg,W/2,527);nvgLineTo(m_vg,W/2+11,534);
        nvgLineJoin(m_vg,NVG_ROUND);nvgLineCap(m_vg,NVG_ROUND);
        nvgStrokeWidth(m_vg,4);nvgStrokeColor(m_vg,WallInk());nvgStroke(m_vg);
    }

    if (!m_dock.empty()) {
        const float w = m_dock.size() * DOCK_SLOT + 22;
        Fill({W / 2 - w / 2, DOCK_Y, w, DOCK_H, 42}, m_theme.box);
        for (const auto& cell : m_cells) if (cell.dock) DrawCell(cell);
        if (focus && focus->dock) Ring(focus->icon);
    }
    if (m_pad && m_current.empty() && m_folder.empty()) {
        // a message goes where they are.
        Layer hints{*this, m_lock.Get(m_now) * (1 - m_island.Get(m_now))};
        DrawHints();
    }
}

void Launcher::DrawHints() {
    const std::string a = gfx::getButton(Button::A), gap = "     ";
    const auto on = FindCell(m_focus);
    const bool folder = on && on->item.kind == Kind::Folder;
    const auto text = m_carry.active
        ? std::string{"\uE0EA  Taşı"} + gap + a + "  Bırak" + gap + gfx::getButton(Button::L) + " " + gfx::getButton(Button::R) + "  Sayfa" + gap
            + gfx::getButton(Button::X) + "  " + i18n::get("Remove") + gap + gfx::getButton(Button::B) + "  Vazgeç"
        : m_edit
        ? a + "  Seç" + gap + gfx::getButton(Button::L) + " " + gfx::getButton(Button::R) + "  Taşı" + gap + gfx::getButton(Button::B) + "  Bitti"
        : a + "  Aç" + gap + gfx::getButton(Button::X) + ("  "+i18n::get(folder?"Size":"Options")) + gap + gfx::getButton(Button::R2) + "  Uygulamalar" + gap
            + gfx::getButton(Button::R3) + "  Düzenle" + gap + gfx::getButton(Button::L3) + "  Kilitle" + gap + gfx::getButton(Button::Y) + "  " + i18n::get("Menu");
    auto c = WallInk();
    c.a = .85f;
    Text(W / 2, 684, 20, c, text, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

void Launcher::DrawEditTools() {
    const float e = m_edit_tween.Get(m_now);
    if (e <= .004f) return;
    Layer layer{*this, e};
    nvgTranslate(m_vg, 0, (e - 1) * 60);
    for (const auto& tool : EditTools()) {
        const auto& b = tool.box;
        const bool off = tool.glyph == glyph::FOLDER && m_selected.size() < 2, done = tool.glyph == glyph::DONE;
        auto ink = done ? m_theme.on_primary : m_theme.on_second_box;
        if (off) ink.a = .45f;
        Fill(b, done ? m_theme.primary : m_theme.box);
        Glyph(tool.glyph, b.x + 27, b.y + b.h / 2, 26, ink);
        Text(b.x + 46, b.y + b.h / 2, 21, ink, tool.title);
        Text(b.x + b.w - 14, b.y + b.h / 2, 22, ink, tool.info, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
    }
}

// ---------------------------------------------------------------- overlays

void Launcher::DrawDrawer() {
    const float p = m_drawer.Get(m_now);
    if (p <= .001f) return;
    constexpr int middle = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, centre = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
    Layer layer{*this, .3f + p * .7f};
    nvgTranslate(m_vg, 0, (1 - p) * (H - 40));
    Fill({0, 40, W, H + 60, 40}, m_theme.low);
    Fill({W / 2 - 22, 48, 44, 5, 2.5f}, m_theme.outline);

    Fill({W / 2 - 340, 62, 680, 60, 30}, m_theme.highest);
    Glyph(glyph::SEARCH, W / 2 - 306, 92, 30, m_theme.soft);
    Text(W / 2 - 276, 92, 25, m_query.empty() ? m_theme.soft : m_theme.ink, m_query.empty() ? "Uygulama ara" : m_query, middle, 520);
    Text(W / 2 + 316, 92, 28, m_theme.soft, gfx::getButton(Button::Y), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);

    if (m_drawer_items.empty()) Text(W / 2, 350, 28, m_theme.soft, "Eşleşen uygulama yok", centre);
    {
        Layer grid{*this};
        nvgIntersectScissor(m_vg, 0, DRAWER_TOP, W, DRAWER_END - DRAWER_TOP);
        nvgTranslate(m_vg, 0, -m_drawer_scroll);
        const float pop = Bezier(EASE_OUT, float(m_now - m_drawer_start) / (.45f * Speed()));
        for (size_t i = 0; i < m_drawer_items.size(); i++) {
            const auto cell = DrawerCell(i);
            if (cell.y - m_drawer_scroll > 680 || cell.y + cell.h - m_drawer_scroll < 120) continue;
            const auto icon = DrawerIcon(i);
            Layer item{*this, pop};
            nvgTranslate(m_vg, 0, (1 - pop) * (24 + (cell.y - m_drawer_scroll) * .08f));
            Icon(m_drawer_items[i], icon);
            Label(Name(m_drawer_items[i]), cell.x + cell.w / 2, icon.y + icon.h + 23, cell.w - 8, m_theme.ink);
        }
        if (m_drawer.to >= 1 && m_current.empty() && m_panel.to <= 0 && !m_drawer_items.empty()) Ring(DrawerIcon(m_drawer_focus));
    }

    if (m_pad && !m_drawer_items.empty()) {
        const std::string gap = "      ";
        const bool on = IsOnHome(m_drawer_items[m_drawer_focus]);
        Text(W / 2, 687, 20, m_theme.soft, std::string{gfx::getButton(Button::A)} + "  Aç" + gap + gfx::getButton(Button::X) + "  " + i18n::get("Options") + gap
            + gfx::getButton(Button::R3) + (on ? "  Ana ekrandan kaldır" : "  Ana ekrana ekle") + gap + gfx::getButton(Button::B) + "  Geri", centre);
    }
}

void Launcher::DrawFolder() {
    if (m_folder.empty()) return;
    const float p = m_folder_tween.Get(m_now);
    if (m_folder_tween.to <= 0 && !m_folder_tween.Busy(m_now)) {
        m_folder.clear();
        return;
    }
    const auto& folder = m_folders[m_folder];
    const auto to = FolderPanel();
    const auto& from = m_folder_from;
    const Rect r{Lerp(from.x, to.x, p), Lerp(from.y, to.y, p), Lerp(from.w, to.w, p), Lerp(from.h, to.h, p), Lerp(from.r, to.r, p)};

    Layer layer{*this};
    auto scrim = m_theme.surface;
    scrim.a = .86f * Clamp(p);
    Fill({0, 0, W, H, 0}, scrim);
    Fill(r, m_theme.high);
    {
        Layer name{*this, p};
        Text(W / 2, to.y - 36 + (1 - p) * 16, 40, m_theme.ink, folder.name, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 800);
        if (m_pad) {
            const std::string gap = "      ";
            Text(W / 2, 687, 20, m_theme.soft, std::string{gfx::getButton(Button::A)} + "  Aç" + gap + gfx::getButton(Button::Y) + "  " + i18n::get("Rename") + gap
                + gfx::getButton(Button::L) + " " + gfx::getButton(Button::R) + "  Boyut" + gap + gfx::getButton(Button::R3) + "  Klasörden çıkar" + gap + gfx::getButton(Button::B) + "  Geri", NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        }
    }
    {
        // how large it is on the home screen.
        Layer sizes{*this, p * 2 - 1};
        const auto chips = SizeChips();
        for (size_t i = 0; i < chips.size(); i++) {
            const auto& b = chips[i];
            const int w = FOLDER_SIZES[i][0], h = FOLDER_SIZES[i][1];
            const bool on = folder.w == w && folder.h == h;
            Fill({b.x, b.y, b.w, b.h, on ? 27.f : b.r}, on ? m_theme.primary : m_theme.high);
            auto c = on ? m_theme.on_primary : m_theme.ink;
            constexpr float one = 11, gap = 2.5f;
            const float left = b.x + 14, top = b.y + b.h / 2 - (h * (one + gap) - gap) / 2;
            c.a = .75f;
            for (int j = 0; j < w * h; j++) Fill({left + (j % w) * (one + gap) * .72f, top + (j / w) * (one + gap), one * .72f, one, 2.5f}, c);
            c.a = 1;
            Text(b.x + b.w - 14, b.y + b.h / 2, 21, c, std::to_string(w) + "×" + std::to_string(h), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
        }
    }
    Layer inside{*this, p * 1.4f - .4f};
    nvgIntersectScissor(m_vg, r.x, r.y, r.w, r.h);
    nvgTranslate(m_vg, r.x, r.y);
    nvgScale(m_vg, r.w / to.w, r.h / to.h);
    nvgTranslate(m_vg, -to.x, -to.y);
    for (size_t i = 0; i < folder.apps.size(); i++) {
        const auto b = FolderCell(i);
        if (b.y < to.y || b.y > to.y + to.h - 100) continue;
        const auto icon = FolderIcon(i);
        Icon(folder.apps[i], icon);
        Text(b.x+b.w/2,b.y+128,20,m_theme.ink,Name(folder.apps[i]),NVG_ALIGN_CENTER|NVG_ALIGN_MIDDLE,b.w-4);
        if (int(i) == m_folder_focus && m_folder_tween.to > 0 && m_current.empty() && m_panel.to <= 0) Ring(icon);
    }
}

void Launcher::DrawPanel() {
    const float p = m_panel.Get(m_now);
    if (p <= .001f) return;
    const auto tiles = PanelTiles();
    const auto box = PanelBox(tiles);
    constexpr int middle = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE;
    Layer layer{*this, std::min(1.f, p * 2)};
    Fill({0, 0, W, H, 0}, nvgRGBAf(0, 0, 0, .5f * Clamp(p)));
    nvgTranslate(m_vg, 0, (p - 1) * (box.h * .55f));
    Fill(box, m_theme.box);

    const auto off = m_theme.night ? m_theme.surface : m_theme.highest;
    for (const auto& t : tiles) {
        const auto& b = t.box;
        const float cy = b.y + b.h / 2;
        Layer tile{*this, t.available ? 1 : .4f};
        switch (t.type) {
            case TileType::Header:
                if (t.on) Fill(b, m_theme.primary);
                if (t.glyph) {
                    Glyph(t.glyph, b.x + b.w / 2, cy, 33, t.on ? m_theme.on_primary : m_theme.ink);
                } else {
                    for (int i = -1; i < 2; i++) Fill({b.x + b.w / 2 - 3, cy + i * 10 - 3, 6, 6, 3}, m_theme.on_primary);
                }
                break;
            case TileType::Slider: DrawSlider(b, t.value, t.glyph, off, true); break;
            case TileType::Small: {
                // what is on is a square with round corners, what is off a pill.
                Rect r = b;
                r.r = t.on ? 24 : b.h / 2;
                Fill(r, t.on ? m_theme.primary : off);
                Glyph(t.glyph, b.x + b.w / 2, cy, 36, t.on ? m_theme.on_primary : m_theme.ink);
                break;
            }
            default: {
                Fill(b, off);
                const float s = b.h - 16;
                if (t.on) Fill({b.x + 8, b.y + 8, s, s, 20}, m_theme.primary);
                Glyph(t.glyph, b.x + 8 + s / 2, cy, 34, t.on ? m_theme.on_primary : m_theme.ink);
                const float x = b.x + s + 18, width = b.w - s - 32;
                Text(x, t.info.empty() ? cy : cy - 13, 22, m_theme.ink, t.title, middle, width);
                Text(x, cy + 14, SMALL, m_theme.soft, t.info, middle, width);
                break;
            }
        }
    }
    // the small tiles have no room for their names.
    const auto& t = tiles[std::clamp<int>(m_panel_focus, 0, tiles.size() - 1)];
    const std::string resize = m_pad ? std::string{gfx::getButton(Button::A)} + " Boyut   " + gfx::getButton(Button::L) + gfx::getButton(Button::R) + " Taşı" : "Boyut için dokun";
    const auto note = m_tile_edit ? resize : !m_pad ? DateText(m_data.tm) : t.info.empty() ? t.title : t.title + " · " + t.info;
    Text(box.x + 310, 93, 20, m_theme.soft, note, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 300);
    auto ring = t.box;
    if (t.type == TileType::Small && t.on) ring.r = 24;
    if (m_panel.to >= 1) Ring(ring);
}

// ---------------------------------------------------------------- windows

void Launcher::DrawWindow(Window& w) {
    if (w.alpha <= .004f) return;
    Layer layer{*this, w.alpha};
    const auto& r = w.cur;
    if (w.splash < 1) {
        Fill(r, m_theme.surface);
        Layer body{*this};
        const float s = r.w / W;
        nvgIntersectScissor(m_vg, r.x, r.y, r.w, r.h);
        nvgTranslate(m_vg, r.x, r.y + (r.h - H * s) / 2);
        nvgScale(m_vg, s, s);
        DrawSettings();
    }
    if (w.splash > 0) {
        Layer splash{*this, w.splash};
        const auto [light, dark] = Colours(w.id);
        Fill(r, nvgLinearGradient(m_vg, r.x, r.y, r.x + r.w * .35f, r.y + r.h, light, dark));
        const float size = std::min({r.w, r.h, 150.f}), cx = r.x + r.w / 2, cy = r.y + r.h / 2;
        Icon(w.id, {cx - size / 2, cy - size / 2, size, size, IconRadius(size)});
    }
}

void Launcher::DrawSettings() {
    const auto& c = m_theme;
    const bool on_top = m_current == SETTINGS && m_panel.to <= 0 && m_drag != Drag::Home;
    constexpr int middle = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, centre = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, right = NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE;

    const bool style=m_category==Style, gallery=style && m_detail>=6;
    if(gallery){
        Glyph(glyph::BACK,54,80,32,c.ink);
        Text(88,80,32,c.ink,"Saat");
        Fill({22,144,428,393,32},c.high);
        {
            Layer live{*this};
            nvgIntersectScissor(m_vg,32,222,408,230);
            nvgTranslate(m_vg,32,222);nvgScale(m_vg,408.f/W,230.f/H);
            DrawWall(WallRect());
            if(m_detail==7){
                nvgTranslate(m_vg,-394.55f,-223.275f);nvgScale(m_vg,1.65f,1.65f);
                WidgetDraw({302,207,650,293,42});
            }else DrawClock();
        }
        Text(236,184,22,c.soft,m_detail==7?"Ana ekran widget’ı":"Kilit ekranı",centre);
        Text(236,493,21,c.primary,"Canlı önizleme",centre);
        Text(236,602,19,c.soft,"B   Vazgeç       X   Uygula",centre);
    } else {
    Glyph(glyph::BACK, 58, 74, 33, c.ink);
    Text(92, 74, 38, c.ink, "Ayarlar");
    {
    Layer list{*this};
    nvgIntersectScissor(m_vg, 0, LIST_Y - 2, 466, 704 - LIST_Y + 2);

    for (int i = 0; i < CATEGORY_COUNT; i++) {
        const auto& item = CATEGORIES[i];
        const auto b = CategoryBox(i);
        if (b.y > 710 || b.y + b.h < LIST_Y - 10) continue;
        const float y = b.y + b.h / 2;
        const bool on = i == m_category;
        if (on) Fill(b, c.second_box);
        Fill({b.x + 9, y - 23, 46, 46, 23}, theme::Tone(item.hue, 30, c.night ? 80 : 88));
        if(i==Language){
            const float x=b.x+32;
            nvgBeginPath(m_vg);nvgCircle(m_vg,x,y,14);nvgEllipse(m_vg,x,y,6,14);
            for(int j=-1;j<=1;j++){nvgMoveTo(m_vg,x-12,y+j*7);nvgLineTo(m_vg,x+12,y+j*7);}
            nvgStrokeColor(m_vg,theme::Tone(item.hue,30,24));nvgStrokeWidth(m_vg,1.7f);nvgStroke(m_vg);
        }else Glyph(item.glyph, b.x + 32, y, 28, theme::Tone(item.hue, 30, c.night ? 22 : 30));
        Text(b.x + 70, y - 11, 24, on ? c.on_second_box : c.ink, item.title, middle, b.w - 88);
        if (i == CATEGORY_COUNT - 1 && m_update == UpdateState::Available) Text(b.x + 70, y + 15, SMALL, c.primary, "Yeni sürüm: " + m_update_version, middle, b.w - 88);
        else Text(b.x + 70, y + 15, SMALL, c.soft, item.info, middle, b.w - 88);
    }
    if (!m_in_pane && on_top) Ring(CategoryBox(m_category));
    }

    }
    Fill({472, 50, 784, 650, 36}, c.low);
    bool stat_read=false;
    const bool details=m_category==Apps&&(m_game_id||!m_info_id.empty());
    if(details){
        Glyph(glyph::BACK,520,90,32,c.ink);
        Text(562,90,31,c.ink,m_game_id?"Oyun bilgileri":"Uygulama bilgileri");
        if(m_game_id){
            auto* data=title::GetAsync(m_game_id);
            int img=m_covers[m_game_id];
            if(img>0)gfx::drawImage(m_vg,820,121,88,88,img,19);
            else Glyph(glyph::PLAY,864,165,52,c.primary);
            Text(864,237,26,c.ink,data&&data->lang.name[0]?data->lang.name:"Oyun",centre,680);
        }else{
            Icon(m_info_id,{820,121,88,88,IconRadius(88)});
            Text(864,237,27,c.ink,Name(m_info_id),centre,670);
        }
    }else if(m_category==Apps){
        Text(506,84,30,c.ink,m_games?"Yüklü oyunlar":"Tüm uygulamalar");
        Text(1212,84,19,c.soft,"X   Sekme değiştir",right);
        for(int j=0;j<2;j++){
            const float left=502+j*364;const bool selected=m_games==bool(j);
            Fill({left,118,358,54,27},selected?c.primary:c.highest);
            Glyph(j?glyph::PLAY:glyph::APPS,left+64,145,25,selected?c.on_primary:c.ink);
            Text(left+196,145,21,selected?c.on_primary:c.ink,j?"Oyunlar":"Uygulamalar",centre);
        }
    }else if(m_category==Language){
        Text(504,90,30,c.ink,"Menü dili");
        Text(1215,91,18,c.soft,"Leylak menüleri ve seçenekler",right);
    }else if(style && m_detail){
        const char* titles[]={"","Duvar kağıtları","Renkler","Renk kontrastı","Simgeler","Düzen","Saat arayüzleri","Widget saati"};
        Glyph(glyph::BACK,520,90,30,c.ink);
        Text(555,90,29,c.ink,titles[m_detail]);
        Fill({1040,64,184,51,26},c.primary);
        Text(1132,90,21,c.on_primary,gallery?"X   Uygula":"X   Bitti",centre);
    } else {
        Text(504,92,32,c.ink,CATEGORIES[m_category].title);
        if(style) Text(1225,92,18,c.soft,"X   Ekran değiştir",right);
    }

    Layer pane{*this};
    if(style && !m_detail) {
        for(int i=0;i<2;++i) {
            const float x=516+i*356;
            const bool on=m_style_lock==(i==0);
            Fill({x-5,126,322,175,19},on?c.primary:c.highest);
            {
                Layer preview{*this};
                nvgIntersectScissor(m_vg,x,131,312,165);
                nvgTranslate(m_vg,x,131);
                nvgScale(m_vg,312.f/W,165.f/H);
                DrawWall(WallRect());
                if(!i) DrawClock();
                else {
                    Fill({205,347,870,160,80},c.low);
                    for(int j=0;j<5;j++) {
                        if(j<int(m_dock.size())) Icon(m_dock[j],{262.f+j*164,372,110,110,55});
                        else Fill({262.f+j*164,372,110,110,55},theme::Tone(j*70,50,72));
                    }
                }
            }
            if(!on) Fill({x,131,312,165,12},nvgRGBA(0,0,0,108));
            Fill({x+62,259,188,34,17},c.low);
            Text(x+156,276,20,c.ink,i?"Ana ekran":"Kilit ekranı",NVG_ALIGN_CENTER|NVG_ALIGN_MIDDLE);
        }
    }
    nvgIntersectScissor(m_vg, 472, PaneTop(), 784, 688 - PaneTop());
    const auto rows = Rows(m_category);
    const auto boxes = LayoutRows(rows);
    const auto plain = [&](size_t i) { return i < rows.size() && !rows[i].option; };
    for (size_t i = 0; i < rows.size(); i++) {
        const auto& row = rows[i];
        const auto& b = boxes[i].box;
        if (b.y > 720 || b.y + b.h < 90) continue;
        const float y = b.y + b.h / 2;
        if (row.option) {
            Text(b.x + 8, b.y - 19, 20, c.primary, row.title);
            const int last = row.labels.size() - 1, value = row.Value();
            for (int j = 0; j <= last; j++) {
                const auto& part = boxes[i].parts[j];
                const float cx = part.x + part.w / 2;
                const bool on = j == value;
                if (part.y > 700 || part.y + part.h < PaneTop() - 10) continue;
                if(style && m_detail==4){
                    const float cy=part.y+51;
                    Fill(part,on?c.second_box:c.high);
                    nvgBeginPath(m_vg);
                    if(j<3) nvgRoundedRect(m_vg,cx-34,cy-34,68,68,j==1?34:j==2?2:18);
                    else if(j==5)nvgRoundedRectVarying(m_vg,cx-34,cy-34,68,68,34,34,3,3);
                    else {
                        for(int k=0;k<128;k++){
                            const float a=k*NVG_PI/64,r=31+(j==3?6:3)*std::cos(a*(j==3?4:12));
                            const float xx=cx+r*std::cos(a),yy=cy+r*std::sin(a);
                            if(k)nvgLineTo(m_vg,xx,yy);else nvgMoveTo(m_vg,xx,yy);
                        }
                        nvgClosePath(m_vg);
                    }
                    nvgFillColor(m_vg,c.primary);nvgFill(m_vg);
                    if(on) Glyph(glyph::DONE,cx,cy,33,c.on_primary);
                    Text(cx,part.y+108,20,c.ink,row.labels[j],centre);
                } else if (row.type == RowType::Face) {
                    DrawFace(j, part, on);
                } else if (row.type == RowType::Clock) {
                    DrawClockTile(m_detail==7?j-1:j, row.labels[j], part, on);
                } else if (row.type == RowType::Wall) {
                    if (j < WALL_OWN) {
                        DrawWallpaper(j, part, c.night);
                    } else if (const int image = WallThumb(m_walls[j - WALL_OWN]); image > 0) {
                        Fill({part.x, part.y, part.w, part.h, 0}, nvgImagePattern(m_vg, part.x, part.y, part.w, part.h, 0, image, 1));
                    } else {
                        Fill({part.x, part.y, part.w, part.h, 0}, c.highest);
                        if (image < 0) Text(cx, part.y + part.h / 2, SMALL, c.soft, "Açılamadı", centre);
                    }
                    // cuts the corners, and marks the one that is used.
                    Corners(part, c.low);
                    if (on) {
                        nvgBeginPath(m_vg);
                        nvgRoundedRect(m_vg, part.x + 2, part.y + 2, part.w - 4, part.h - 4, part.r - 2);
                        nvgStrokeWidth(m_vg, 4);
                        nvgStrokeColor(m_vg, c.primary);
                        nvgStroke(m_vg);
                        Fill({part.x + part.w - 38, part.y + 12, 26, 26, 13}, c.primary);
                        Glyph(glyph::DONE, part.x + part.w - 25, part.y + 25, 18, c.on_primary);
                    }
                    Text(cx, part.y + part.h - 20, 20, c.ink, row.labels[j], centre);
                } else if (row.type == RowType::Colour) {
                    const float hue = j ? HUES[j - 1] : OwnWall() ? m_wall_hue : HUES[std::clamp<int>(m_wall.Get(), 0, 3)], cy = part.y + 32;
                    if (on) Fill({cx - 32, cy - 32, 64, 64, 32}, c.primary);
                    if (on) Fill({cx - 28, cy - 28, 56, 56, 28}, c.low);
                    // the three colours it makes.
                    const auto slice = [&](float from, float to, NVGcolor colour) {
                        nvgBeginPath(m_vg);
                        nvgMoveTo(m_vg, cx, cy);
                        nvgArc(m_vg, cx, cy, 24, from, to, NVG_CW);
                        nvgClosePath(m_vg);
                        nvgFillColor(m_vg, colour);
                        nvgFill(m_vg);
                    };
                    slice(NVG_PI, 2 * NVG_PI, theme::Tone(hue, 36, 80));
                    slice(0, NVG_PI / 2, theme::Tone(hue + 60, 24, 70));
                    slice(NVG_PI / 2, NVG_PI, theme::Tone(hue, 15, 60));
                    Text(cx, part.y + 82, SMALL, on ? c.primary : c.soft, row.labels[j], centre, part.w + 4);
                } else {
                    // connected buttons: the chosen one is round on all sides.
                    const bool lines = row.columns != 0;
                    const float l = on ? 30 : lines ? 16 : !j ? 30 : 9, e = on ? 30 : lines ? 16 : j == last ? 30 : 9;
                    nvgBeginPath(m_vg);
                    nvgRoundedRectVarying(m_vg, part.x, part.y, part.w, part.h, l, e, e, l);
                    nvgFillColor(m_vg, on ? c.primary : c.highest);
                    nvgFill(m_vg);
                    Text(cx, part.y + part.h / 2, 21, on ? c.on_primary : c.ink, row.labels[j], centre, part.w - 10);
                }
            }
            continue;
        }

        if(details&&row.title=="Kaldır"){
            Fill({796,y-36,136,48,24},c.second_box);
            Glyph(glyph::TRASH,864,y-12,29,c.on_second_box);
            Text(864,y+27,19,c.ink,"Kaldır",centre);
            continue;
        }
        if(gallery&&row.type==RowType::Slider){
            Fill(b,c.high);Text(b.x+24,b.y+26,21,c.ink,row.title);
            Text(b.x+b.w-24,b.y+26,19,c.soft,row.value,right);
            const float w=b.w-52,x=b.x+26,cy=b.y+72;
            Fill({x,cy-13,w,26,13},c.second_box);
            if(row.bar>0)Fill({x,cy-13,w*row.bar,26,13},c.primary);
            for(int k=0;k<3;k++)Fill({x+10+(w-20)*k/2-3,cy-3,6,6,3},k<row.bar*2?c.on_primary:c.primary);
            Fill({x+w*row.bar-3,cy-22,6,44,3},c.primary);
            continue;
        }
        if(style && !m_detail && row.type==RowType::Button){
            if(i==0){
                Fill({b.x+187,b.y+1,354,60,30},c.second_box);
                Glyph(glyph::DISPLAY,b.x+231,y-2,28,c.on_second_box);
                Text(b.x+383,y-2,23,c.on_second_box,row.title,centre);
                continue;
            }
            nvgBeginPath(m_vg);
            const float u=i==1?28:5,d=i+1==rows.size()?28:5;
            nvgRoundedRectVarying(m_vg,b.x,b.y,b.w,b.h,u,u,d,d);
            nvgFillColor(m_vg,c.high);nvgFill(m_vg);
            const float cx=b.x+b.w-52;
            Fill({cx-32,y-28,64,56,18},c.low);
            const char* shapes[]={"Yumuşak kare","Daire","Kare","Dört yaprak","Kurabiye","Kemer"};
            const char* levels[]={"Varsayılan","Orta","Yüksek"};
            std::string sub;
            if(m_style_lock){
                if(i==1){Text(cx,y-10,20,c.primary,"09",centre);Text(cx,y+10,20,c.primary,"30",centre);sub="Stil, kadran genişliği ve renk";}
                else Glyph(glyph::LOCK,cx,y,32,c.primary);
            } else if(i==1){
                for(int k=0;k<3;k++){
                    nvgBeginPath(m_vg);nvgMoveTo(m_vg,cx,y);
                    nvgArc(m_vg,cx,y,21,k==0?NVG_PI:(k-1)*NVG_PI/2,k==0?2*NVG_PI:k*NVG_PI/2,NVG_CW);
                    nvgClosePath(m_vg);nvgFillColor(m_vg,k==0?c.primary:k==1?c.third:c.outline);nvgFill(m_vg);
                }
            } else if(i==2){
                sub=levels[std::clamp<int>(m_contrast.Get(),0,2)];
                Fill({cx-23,y-15,46,30,15},c.primary);Fill({cx-12,y-12,24,24,12},c.low);Fill({cx-7,y-7,14,14,7},c.primary);
            } else if(i==3){
                sub=shapes[std::clamp<int>(m_shape.Get(),0,5)];
                IconShape({cx-21,y-21,42,42,IconRadius(42)});nvgFillColor(m_vg,c.ink);nvgFill(m_vg);
            } else {
                sub=std::to_string(Columns())+" sütun";
                for(int k=0;k<16;k++)Fill({cx-17+(k%4)*10,y-17+(k/4)*10,5,5,2.5f},c.primary);
            }
            Text(b.x+24,sub.empty()?y:y-11,23,c.ink,row.title);
            if(!sub.empty())Text(b.x+24,y+15,18,c.soft,sub);
            continue;
        }
        const float up = i && plain(i - 1) ? 6 : 22, down = plain(i + 1) ? 6 : 22;
        nvgBeginPath(m_vg);
        nvgRoundedRectVarying(m_vg, b.x, b.y, b.w, b.h, up, up, down, down);
        nvgFillColor(m_vg, c.high);
        nvgFill(m_vg);
        if(m_category==Apps && m_games && !details && i<m_titles.size()){
            const auto id=m_titles[i];
            auto data=title::GetAsync(id);
            int& img=m_covers[id];
            if(!img && data && !data->icon.empty()){
                const auto pic=ImageLoadFromMemory(data->icon,ImageFlag_JPEG);
                img=pic.data.empty()?-1:nvgCreateImageRGBA(m_vg,pic.w,pic.h,0,pic.data.data());
            }
            if(img>0)gfx::drawImage(m_vg,b.x+22,y-29,58,58,img,14);
            else Glyph(glyph::PLAY,b.x+51,y,32,c.primary);
            const bool named=data && data->lang.name[0];
            Text(b.x+106,y-12,24,c.ink,named?std::string(data->lang.name):row.title,middle,b.w-130);
            if(!stat_read&&!m_stats.contains(id)){ReadStats(id);stat_read=true;}
            auto found=m_stats.find(id);
            Text(b.x+106,y+16,19,c.soft,found==m_stats.end()?"Yükleniyor…":found->second.space+"   ·   "+found->second.version,middle,b.w-130);
            continue;
        }
        if(details && row.title=="Dosya konumu"){
            Text(b.x+24,y-14,22,c.ink,row.title);
            Text(b.x+24,y+15,19,c.soft,row.value,middle,b.w-48);
            continue;
        }
        if((m_category==Apps&&!m_games&&!details&&i<m_sorted_apps.size())||m_category==Language){
            const bool lang=m_category==Language;
            const float x=b.x+(lang?28:106);
            if(lang){
                const bool checked=App::GetLanguage()==languages[i];
                Fill({b.x+b.w-62,y-14,28,28,14},checked?c.primary:c.outline);
                Fill({b.x+b.w-59,y-11,22,22,11},c.high);
                if(checked)Fill({b.x+b.w-55,y-7,14,14,7},c.primary);
            } else Icon(m_sorted_apps[i],{b.x+22,y-29,58,58,IconRadius(58)});
            Text(x,y-12,24,c.ink,row.title,middle,b.w-160);
            Text(x,y+16,19,c.soft,row.value);
            continue;
        }
        switch (row.type) {
            case RowType::Button:
                Text(b.x + 24, y, 24, c.primary, row.title);
                if (!row.value.empty()) Text(b.x + b.w - 24, y, 21, c.soft, row.value, right);
                break;
            case RowType::Switch: {
                Text(b.x + 24, row.value.empty() ? y : y - 13, 24, c.ink, row.title);
                Text(b.x + 24, y + 16, 19, c.soft, row.value);
                const Rect track{b.x + b.w - 88, y - 19, 66, 38, 19};
                Fill(track, row.on ? c.primary : c.outline);
                if (row.on) {
                    Fill({track.x + 32, track.y + 4, 30, 30, 15}, c.on_primary);
                    Glyph(glyph::DONE, track.x + 47, y, 21, c.primary);
                } else {
                    Fill({track.x + 2.5f, track.y + 2.5f, 61, 33, 16.5f}, c.highest);
                    Fill({track.x + 10, track.y + 9, 20, 20, 10}, c.outline);
                }
                break;
            }
            case RowType::Slider:
                Text(b.x + 24, b.y + 30, 24, c.ink, row.title);
                Text(b.x + b.w - 24, b.y + 30, 21, c.soft, row.value, right);
                DrawSlider({b.x + 22, b.y + 60, b.w - 44, 30, 15}, row.bar, nullptr, c.second_box, true);
                break;
            case RowType::Bar:
                Text(b.x + 24, b.y + 34, 24, c.ink, row.title);
                Text(b.x + b.w - 24, b.y + 34, 21, c.soft, row.value, right);
                Fill({b.x + 24, b.y + 68, b.w - 48, 14, 7}, c.second_box);
                if (row.bar > .01f) Fill({b.x + 24, b.y + 68, std::max(14.f, (b.w - 48) * row.bar), 14, 7}, c.primary);
                break;
            default:
                Text(b.x + 24, y, 24, c.ink, row.title, middle, row.value.size() > 20 ? 420 : 520);
                Text(b.x + b.w - 24, y, 22, c.soft, row.value, right, 400);
                break;
        }
    }
    if (m_in_pane && on_top && m_row < int(boxes.size())) {
        auto b = rows[m_row].columns ? boxes[m_row].parts[Part(rows[m_row])] : boxes[m_row].box;
        if (!rows[m_row].option) b.r = 18;
        if(style&&!m_detail&&!m_row)b={b.x+187,b.y+1,354,60,30};
        if(details && rows[m_row].title=="Kaldır")b={796,b.y+3,136,48,24};
        Ring(b);
    }
}

// ---------------------------------------------------------------- on top

void Launcher::DrawStatus() {
    const float e = m_edit_tween.Get(m_now);
    if (e >= 1) return;
    Layer layer{*this, 1 - e};
    // white on what is dark in both themes.
    const bool app = !m_current.empty() && m_current != SETTINGS;
    const float white = app ? 1 : Clamp(m_panel.Get(m_now) * 1.4f), lock = m_lock.Get(m_now);
    const bool settings = m_current == SETTINGS && lock > .5f;
    const auto ink = nvgLerpRGBA(settings ? m_theme.ink : WallInk(), White(), white);
    const auto paper = ink.r > .5f ? nvgRGB(20, 20, 20) : White();
    if (const float p = Clamp(lock * 1.7f - .7f); p > 0) {
        // up a little, and away.
        Layer clock{*this, p};
        Text(36, 27 - (1 - p) * 14, 26, ink, TimeText(m_data.tm));
    }

    float x = 1246;
    if (m_has_battery) {
        // with the number inside.
        auto faint = ink;
        faint.a = .42f;
        Fill({x - 50, 14, 50, 27, 9}, faint);
        Fill({x - 50, 14, std::max(8.f, 50 * m_battery / 100.f), 27, 9}, m_charging ? theme::Tone(145, 45, 72) : m_battery <= 15 ? theme::Tone(30, 60, 62) : ink);
        Fill({x + 2.5f, 22, 3, 11, 1.5f}, faint);
        Text(x - 25, 28, 20, paper, std::to_string(m_battery), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        x -= 62;
    }
    if (m_device.airplane) {
        Glyph(glyph::AIRPLANE, x - 13, 27.5f, 26, ink);
    } else {
        auto wifi = ink;
        if (!m_data.ip) wifi.a = .35f;
        Glyph(glyph::WIFI, x - 13, 27, 28, wifi);
    }
    if (!App::IsApplication()) {
        Text(x - 38, 28, 19, ink, "Applet modu", NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
    }
}

// a short message, over the dock.
void Launcher::DrawIsland() {
    if (m_island.to > 0 && m_now > m_island_end) m_island.To(0, m_now, .25f, EASE);
    const float p = m_island.Get(m_now);
    if (p <= .01f) return;
    nvgFontSize(m_vg, 22);
    float bounds[4];
    nvgTextAlign(m_vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
    nvgTextBounds(m_vg, 0, 0, m_message.c_str(), nullptr, bounds);
    const float w = bounds[2] - bounds[0] + 60, y = 654 + (1 - p) * 30;
    Layer layer{*this, p};
    Fill({W / 2 - w / 2, y, w, 50, 25}, m_theme.inverse);
    Text(W / 2, y + 25, 22, m_theme.on_inverse, m_message, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

void Launcher::DrawLock() {
    const float p = m_lock.Get(m_now);
    if (p >= 1) {
        if (m_drag != Drag::LockPull && m_lock.to >= 1) m_lock_cover = false;
        return;
    }
    constexpr int centre = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
    // over a window the wallpaper is wiped in with the finger. it does not move
    // itself, and over the home screen it is there already.
    const bool wipe = LockWipes();
    if (wipe) {
        Layer wall{*this};
        nvgIntersectScissor(m_vg, 0, 0, W, (1 - p) * H);
        DrawWall(WallRect());
    }
    Layer layer{*this, wipe ? 1 : m_lock_cover ? Clamp((.7f - p) * 2.2f) : 1 - p};
    nvgTranslate(m_vg, 0, -p * H);
    const auto ink = WallInk();
    DrawClock();
    if (m_has_battery) {
        Text(W / 2, 566, 23, ink, "%" + std::to_string(m_battery) + (m_charging ? " · Şarj oluyor" : ""), centre);
    }
    Fill({W / 2 - 27, 588, 54, 54, 27}, m_theme.second_box);
    Glyph(glyph::LOCK, W / 2, 615, 28, m_theme.on_second_box);
    Text(W / 2, 672, 21, ink, std::string{gfx::getButton(Button::A)} + "  ya da yukarı kaydırarak kilidi aç", centre);
}

// whether something other than the home screen is behind the lock screen.
auto Launcher::LockWipes() -> bool {
    return !m_windows.empty() || !m_folder.empty() || m_drawer.Get(m_now) > 0 || m_panel.Get(m_now) > 0;
}

// the arrow that follows the finger from the side of the screen.
void Launcher::DrawBack() {
    const float p = m_arrow.Get(m_now);
    if (p <= .01f) return;
    const bool ready = m_drag_ready;
    // it gets stiffer, the further it is pulled.
    const float far = p < 1 ? p : 1 + (1 - 1 / (1 + (p - 1) * .6f)) * .5f;
    const float h = 52, w = h + std::max(0.f, far - .75f) * 46, reach = far * 74;
    const float x = m_arrow_right ? W - reach : reach - w;
    Layer layer{*this, p * 2.2f};
    Fill({x, m_arrow_y - h / 2, w, h, h / 2}, ready ? m_theme.primary : m_theme.second_box);
    const float cx = x + w / 2, size = 8;
    nvgBeginPath(m_vg);
    nvgMoveTo(m_vg, cx + size * .45f, m_arrow_y - size);
    nvgLineTo(m_vg, cx - size * .55f, m_arrow_y);
    nvgLineTo(m_vg, cx + size * .45f, m_arrow_y + size);
    nvgLineCap(m_vg, NVG_ROUND);
    nvgLineJoin(m_vg, NVG_ROUND);
    nvgStrokeWidth(m_vg, 3.6f);
    nvgStrokeColor(m_vg, ready ? m_theme.on_primary : m_theme.on_second_box);
    nvgStroke(m_vg);
}

void Launcher::DrawGestureBar() {
    const bool white = (!m_current.empty() && m_current != SETTINGS) || m_panel.Get(m_now) > .5f;
    auto c = white ? White() : m_current == SETTINGS && m_lock.Get(m_now) > .5f ? m_theme.ink : WallInk();
    c.a = .85f;
    const float w = m_drag == Drag::Home ? 174 : 144;
    Fill({W / 2 - w / 2, 709, w, 5, 2.5f}, c);
}

// ---------------------------------------------------------------- frame

void Launcher::Draw(NVGcontext* vg) {
    m_vg = vg;
    m_alpha = 1;
    m_now = Now();
    m_dt = std::clamp(float(m_now - m_last), 0.f, .034f);
    m_last = m_now;
    float t[6];
    nvgCurrentTransform(vg, t);
    m_base_scale = std::max(.1f, std::hypot(t[0], t[1]));

    m_data = MenuBase::GetPolledData();
    UpdateTheme();
    m_device.Tick();
    const bool shows_device = m_panel.to > 0 || m_current == SETTINGS || m_device_time < 0;
    if (shows_device && m_drag != Drag::Slider && m_now - m_device_time > 1) {
        m_device_time = m_now;
        m_device.Refresh();
    }
    if (m_has_battery && m_now - m_battery_time > 5) {
        m_battery_time = m_now;
        PsmChargerType charger{};
        psmGetBatteryChargePercentage(&m_battery);
        psmGetChargerType(&charger);
        m_charging = charger != PsmChargerType_Unconnected;
    }

    if (!m_events.empty()) {
        std::vector<Event> due;
        for (auto it = m_events.begin(); it != m_events.end();) {
            if (it->time <= m_now) {
                due.emplace_back(std::move(*it));
                it = m_events.erase(it);
            } else {
                ++it;
            }
        }
        for (const auto& event : due) event.run();
    }
    StepWindows(m_dt);
    // before the icons of the home screen, as only a few load in a frame.
    for (const auto& w : m_windows) {
        if (const auto e = Find(w.id)) m_menu.LoadIcon(vg, *e);
    }

    const auto glide = [this](float& v, float to, float speed) {
        if (std::abs(v - to) < .001f) {
            v = to;
            return false;
        }
        v += (to - v) * (1 - std::exp(-speed * m_dt / Speed()));
        return true;
    };
    bool moves = m_carry.lifted || m_hold >= 0;
    m_thumb_read = false;
    for (auto it = m_shift.begin(); it != m_shift.end();) {
        moves = true;
        const float f = std::exp(-14 * m_dt / Speed());
        it->second.x *= f;
        it->second.y *= f;
        it = std::abs(it->second.x) + std::abs(it->second.y) < .5f ? m_shift.erase(it) : std::next(it);
    }
    if(m_drag==Drag::Pages || std::abs(m_scroll-m_page)>.012f)m_page_motion=m_now;
    if (m_drag != Drag::Pages) moves |= glide(m_scroll, m_page, 13);
    moves |= m_now-m_page_motion<.68;
    if (m_drag != Drag::DrawerScroll) moves |= glide(m_drawer_scroll, m_drawer_target, m_flung ? 5 : 16);
    if (m_drag != Drag::Pane) moves |= glide(m_pane_scroll, m_pane_target, m_flung ? 5 : 18);
    if (m_drag != Drag::List) moves |= glide(m_list_scroll, m_list_target, 18);
    if (m_flung && std::abs(m_pane_scroll - m_pane_target) + std::abs(m_drawer_scroll - m_drawer_target) < 1) m_flung = false;
    if (!m_windows.empty()) moves |= std::ranges::any_of(m_windows, &Window::running);
    for (const auto* tween : {&m_edit_tween, &m_drawer, &m_folder_tween, &m_arrow, &m_panel, &m_lock, &m_away, &m_island}) {
        moves |= tween->Busy(m_now);
    }
    // the app draws at half the rate when nothing happens.
    if (moves || !m_events.empty() || !m_bounce.empty() || m_launching || m_drag != Drag::None || m_now < m_island_end + .5
        || m_now - m_cascade < 1.4 * LockSpeed() || m_now - m_drawer_start < .5 * Speed()) {
        App::GetApp()->m_active_frame = true;
    }

    const bool covered = !m_windows.empty() && !m_windows.back().running && m_windows.back().id == m_current && m_drag != Drag::Home;
    if (!covered) {
        Layer layer{*this};
        static constexpr float zooms[]{1.1f, 1, 1.18f, 1.12f, 1.32f, 1.16f, 1, 1}, times[]{.8f, 1, .76f, .68f, .95f, .72f, 1, 1};
        const int type = std::clamp<int>(m_casc.Get(), 0, 7);
        // in and out again, so that it starts and ends where it was.
        const float at = Clamp(float(m_now - m_cascade) / (times[type] * LockSpeed()));
        const float zoom = 1 + (zooms[type] - 1) * .6f * std::sin(NVG_PI * std::sqrt(at));
        nvgTranslate(vg, W / 2, H / 2);
        nvgScale(vg, zoom, zoom);
        nvgTranslate(vg, -W / 2, -H / 2);
        DrawWall(WallRect());
    }
    if (!covered) {
        DrawHome();
        DrawEditTools();
        DrawCarry();
        DrawCarryTools();
        DrawDrawer();
        DrawFolder();
    }
    for (auto& w : m_windows) DrawWindow(w);
    DrawPanel();
    DrawLock();
    DrawStatus();
    DrawIsland();
    DrawBack();
    DrawGestureBar();
}
