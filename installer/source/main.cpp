// Leylak Installer: one screen, one button to install and one to go back.
#include "core.hpp"
#include "lang.hpp"

#include <switch.h>
#include <SDL2/SDL.h>
#include <curl/curl.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <vector>

#ifdef TEST
#include <cstdio>
namespace core { void SetUrl(const std::string& url); }
#endif

namespace {

// everything is drawn for 1280x720, on a picture of 1920x1080.
constexpr float K = 1.5f;

struct Color { u8 r, g, b, a{255}; };
constexpr Color BACK{0x1C, 0x2B, 0x4A}, SHAPE{0x22, 0x33, 0x56}, CARD{0x27, 0x39, 0x62}, INK{0xF0, 0xE2, 0xFF}, SOFT{0xB4, 0xC2, 0xEC},
    PRIMARY{0xF0, 0xE2, 0xFF}, ON_PRIMARY{0x1C, 0x2B, 0x4A}, SECOND{0x3A, 0x4F, 0xA3}, PETAL_OUT{0x6E, 0x8F, 0xE0}, PETAL_IN{0xA7, 0xB8, 0xFF};

SDL_Renderer* R;
size_t g_language{}, g_script{}; // what is said, and whose signs are used for it
float g_fade = 1, g_down{}; // of all that is drawn: how much is seen, and how far it is moved down
auto T(lang::Id id) -> const char* { return lang::LANGUAGES[g_language].text[id]; }

// ---- shapes: white pictures with smooth edges, that get their color when drawn.
auto Mask(int w, int h, const std::function<bool(float, float)>& inside) -> SDL_Texture* {
    std::vector<u32> px(w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int n{};
        for (int s = 0; s < 16; s++) n += inside(x + (s % 4 + .5f) / 4, y + (s / 4 + .5f) / 4);
        px[y * w + x] = 0x00FFFFFF | static_cast<u32>(n * 255 / 16) << 24;
    }
    auto t = SDL_CreateTexture(R, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    SDL_UpdateTexture(t, nullptr, px.data(), w * 4);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    return t;
}

void Draw(SDL_Texture* t, float x, float y, float w, float h, Color c, float angle = 0, SDL_FPoint pivot = {}) {
    SDL_SetTextureColorMod(t, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t, static_cast<u8>(c.a * g_fade));
    const SDL_FRect to{x * K, (y + g_down) * K, w * K, h * K};
    pivot = {pivot.x * K, pivot.y * K};
    SDL_RenderCopyExF(R, t, nullptr, &to, angle, &pivot, SDL_FLIP_NONE);
}

void DrawShape(SDL_Texture* t, float x, float y, float w, float h, Color c) { Draw(t, x, y, w, h, c); }

void Round(float x, float y, float w, float h, float r, Color c) {
    static std::map<std::array<int, 3>, SDL_Texture*> cache;
    const int pw = std::lround(w * K), ph = std::lround(h * K);
    if (pw <= 0 || ph <= 0) return;
    const float pr = std::min({r * K, pw / 2.f, ph / 2.f});
    if (cache.size() > 160) {
        for (auto& [_, t] : cache) SDL_DestroyTexture(t);
        cache.clear();
    }
    auto& t = cache[{pw, ph, static_cast<int>(pr)}];
    if (!t) t = Mask(pw, ph, [=](float a, float b) {
        const float dx = std::max({pr - a, a - (pw - pr), 0.f}), dy = std::max({pr - b, b - (ph - pr), 0.f});
        return dx * dx + dy * dy <= pr * pr;
    });
    Draw(t, x, y, pw / K, ph / K, c);
}

// ---- text
FT_Library g_ft;
FT_Face g_face;
std::vector<FT_Face> g_system; // of the console: one for each group of languages

struct Glyph { SDL_Texture* t; int w, h, x, y; float advance; };

// the same sign can look different in Chinese and in Japanese: the font of the language goes first.
auto SystemFace(u32 code) -> FT_Face {
    const std::string_view is{lang::LANGUAGES[g_script].code};
    const size_t first = is == "zh-Hans" ? 1 : is == "zh-Hant" ? 3 : is == "ko" ? 4 : 0;
    if (first < g_system.size() && code > 0x2E80 && FT_Get_Char_Index(g_system[first], code)) return g_system[first];
    for (const auto face : g_system) if (FT_Get_Char_Index(face, code)) return face;
    return g_system.empty() ? g_face : g_system[0];
}

auto GetGlyph(u32 code, int size, bool own) -> const Glyph& {
    static std::map<std::tuple<u32, int, FT_Face>, Glyph> cache;
    const auto face = own ? g_face : SystemFace(code);
    const std::tuple key{code, size, face};
    if (const auto it = cache.find(key); it != cache.end()) return it->second;
    FT_Set_Pixel_Sizes(face, 0, std::lround(size * K));
    Glyph g{};
    if (!FT_Load_Char(face, code, FT_LOAD_RENDER | FT_LOAD_NO_HINTING)) {
        const auto& b = face->glyph->bitmap;
        g = {nullptr, static_cast<int>(b.width), static_cast<int>(b.rows), face->glyph->bitmap_left, face->glyph->bitmap_top, face->glyph->linearHoriAdvance / 65536.f};
        if (b.width && b.rows) {
            std::vector<u32> px(b.width * b.rows);
            for (u32 y = 0; y < b.rows; y++) for (u32 x = 0; x < b.width; x++) px[y * b.width + x] = 0x00FFFFFF | static_cast<u32>(b.buffer[y * b.pitch + x]) << 24;
            g.t = SDL_CreateTexture(R, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, b.width, b.rows);
            SDL_UpdateTexture(g.t, nullptr, px.data(), b.width * 4);
            SDL_SetTextureBlendMode(g.t, SDL_BLENDMODE_BLEND);
        }
    }
    return cache[key] = g;
}

enum class Align { Left, Center, Right };

// y is the line the letters stand on. returns the width.
auto Text(const std::string& s, float x, float y, int size, int weight, Color c, Align align = Align::Left, bool draw = true) -> float {
    const auto codes = [&](const auto& f) {
        for (const u8* p = reinterpret_cast<const u8*>(s.c_str()); *p;) {
            u32 code;
            const auto n = decode_utf8(&code, p);
            if (n <= 0) break;
            p += n;
            f(code);
        }
    };
    // the thick letters are of our own font, when it has all that are in the text.
    bool own = weight >= 600;
    codes([&](u32 code) { own = own && FT_Get_Char_Index(g_face, code); });
    const auto each = [&](const auto& f) { codes([&](u32 code) { f(GetGlyph(code, size, own)); }); };
    float w{};
    each([&](const Glyph& g) { w += g.advance; });
    if (!draw) return w / K;
    float at = x * K - (align == Align::Center ? w / 2 : align == Align::Right ? w : 0);
    each([&](const Glyph& g) {
        if (g.t) Draw(g.t, std::round(at + g.x) / K, (std::round(y * K) - g.y) / K, g.w / K, g.h / K, c);
        at += g.advance;
    });
    return w / K;
}

// the size at which it fits.
auto Size(const std::string& s, float w, int size, int weight) -> int {
    const float is = Text(s, 0, 0, size, weight, {}, Align::Left, false);
    return is > w ? static_cast<int>(size * w / is) : size;
}

// cuts what does not fit.
auto Fit(std::string s, float w, int size, int weight) -> std::string {
    if (Text(s, 0, 0, size, weight, {}, Align::Left, false) <= w) return s;
    while (!s.empty() && Text(s + "…", 0, 0, size, weight, {}, Align::Left, false) > w) {
        do s.pop_back(); while (!s.empty() && (s.back() & 0xC0) == 0x80);
    }
    return s + "…";
}

// ---- the flower of Leylak. how far each petal is open goes from 0 to 1.
// the picture of one petal, its foot is at 136.
constexpr int W = 72, H = 150;
auto Petal() -> SDL_Texture* {
    static const auto petal = Mask(W * 4, H * 4, [](float px, float py) {
        const float tx = std::abs(px / 4 - W / 2.f), yy = py / 4 + 42;
        if (yy > 178 || yy < 56) return false;
        // the side of the petal: a curve from its foot up to its point.
        float a{}, b = 1;
        const auto at = [](float t, float p0, float p1, float p2, float p3) { const float u = 1 - t; return u * u * u * p0 + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * p3; };
        for (int i = 0; i < 14; i++) { const float m = (a + b) / 2; (at(m, 178, 150, 98, 56) > yy ? a : b) = m; }
        return tx <= 128 - at(a, 128, 92, 88, 128);
    });
    return petal;
}

void Flower(float x, float y, float s, float open) {
    const auto petal = Petal();
    // the petals open one after the other, and may go a little too far.
    const auto part = [open](float from, float to) { return open >= 1 ? open : std::clamp((open - from) / (to - from), 0.f, 1.f); };
    const auto one = [&](float angle, float at, Color c) {
        const float p = std::clamp(at, 0.f, 1.2f), z = s * (.55f + .45f * p);
        // the foot of the petal is at 178 - 42 = 136 in its picture.
        Draw(petal, x - W / 2.f * z, y - 136 * z, W * z, H * z, c, angle * p, {W / 2.f * z, 136 * z});
    };
    one(-62, part(.45f, 1), PETAL_OUT);
    one(62, part(.5f, 1), PETAL_OUT);
    one(-31, part(0, .5f), PETAL_IN);
    one(31, part(.08f, .6f), PETAL_IN);
    one(0, 1, INK);
    const float w = 100 * s * (.4f + .6f * std::clamp(open, 0.f, 1.f));
    Round(x - w / 2, y + 18 * s, w, 14 * s, 7 * s, INK);
}

// what flies away when the flower is open. t is in seconds.
void Burst(SDL_Texture* wave, float x, float y, float t) {
    if (t < 0 || t > 1.8f) return;
    const auto out = [](float p) { p = 1 - std::clamp(p, 0.f, 1.f); return 1 - p * p * p; };
    const float size = 120 + 620 * out(t / 1.1f);
    Draw(wave, x - size / 2, y - size / 2, size, size, {0x6E, 0x8F, 0xE0, static_cast<u8>(90 * std::clamp(1 - t / 1.1f, 0.f, 1.f))}, t * 40, {size / 2, size / 2});
    for (int i = 0; i < 14; i++) {
        const float angle = i * 6.2832f / 14 + .3f * (i % 3), far = (170 + 45 * (i % 4)) * out(t / 1.4f), z = .16f + .05f * (i % 3);
        const float px = x + far * std::cos(angle), py = y + far * std::sin(angle) + 90 * t * t;
        const Color c = i % 3 == 0 ? INK : i % 3 == 1 ? PETAL_IN : PETAL_OUT;
        Draw(Petal(), px - W / 2.f * z, py - H / 2.f * z, W * z, H * z, {c.r, c.g, c.b, static_cast<u8>(255 * std::clamp((1.8f - t) / .8f, 0.f, 1.f))},
            angle * 57.3f + 90 + t * (i % 2 ? 160 : -160), {W / 2.f * z, H / 2.f * z});
    }
}

struct Button { float x, y, w, h; };

// ---- the page on which a language is chosen.
struct Picker {
    static constexpr int COLUMNS = 3, COUNT = std::size(lang::LANGUAGES);
    static constexpr Button SHEET{110, 34, 1060, 652}, BACK_TO{930, 62, 200, 48};

    bool open{};
    int at{};
    float shown{}, x{}, y{}; // x and y: where the ring is, it glides

    static auto Cell(int i) -> Button { return {150.f + i % COLUMNS * 330, 136.f + i / COLUMNS * 86, 320, 74}; }

    void Open() {
        open = true;
        at = g_language;
        x = Cell(at).x, y = Cell(at).y;
    }

    void Move(int dx, int dy) {
        const int column = at % COLUMNS + dx, to = at + dx + dy * COLUMNS;
        if (column >= 0 && column < COLUMNS && to >= 0 && to < COUNT) at = to;
        else if (dy > 0 && at / COLUMNS < (COUNT - 1) / COLUMNS) at = COUNT - 1;
    }

    void Draw(const std::function<bool(const Button&)>& held);
};


auto Pill(const Button& b, const char* key, const std::string& label, Color back, Color ink, bool pressed) {
    const float g = pressed ? 3 : 0;
    Round(b.x + g, b.y + g, b.w - g * 2, b.h - g * 2, b.h / 2, back);
    Round(b.x + 16, b.y + b.h / 2 - 17, 34, 34, 17, ink);
    Text(key, b.x + 33, b.y + b.h / 2 + 7, 20, 700, back, Align::Center);
    Text(label, b.x + 64, b.y + b.h / 2 + 8, Size(label, b.w - 94, 23, 650), 650, ink);
}

auto Name(const core::Nro& nro) -> std::string {
    if (!nro.ok) return "—";
    if (nro.name.empty()) return "hbmenu";
    return nro.version.empty() ? nro.name : nro.name + " " + nro.version;
}

void Picker::Draw(const std::function<bool(const Button&)>& held) {
    shown += ((open ? 1 : 0) - shown) * .22f;
    if (!open && shown < .01f) { shown = 0; return; }
    const auto to = Cell(at);
    x += (to.x - x) * .35f, y += (to.y - y) * .35f;

    static const auto tick = Mask(48, 48, [](float px, float py) {
        const auto far = [&](float ax, float ay, float bx, float by) {
            const float t = std::clamp(((px - ax) * (bx - ax) + (py - ay) * (by - ay)) / ((bx - ax) * (bx - ax) + (by - ay) * (by - ay)), 0.f, 1.f);
            return std::hypot(px - ax - t * (bx - ax), py - ay - t * (by - ay));
        };
        return std::min(far(10, 25, 20, 35), far(20, 35, 39, 14)) <= 3.2f;
    });

    g_fade = shown;
    SDL_SetRenderDrawColor(R, 0x0C, 0x14, 0x28, static_cast<u8>(190 * shown));
    SDL_RenderFillRect(R, nullptr);
    g_down = (1 - shown) * 70;
    Round(SHEET.x, SHEET.y, SHEET.w, SHEET.h, 40, SHAPE);
    Text("Language", 152, 100, 42, 700, INK);
    Pill(BACK_TO, "B", T(lang::Back), CARD, INK, held(BACK_TO));
    Round(x - 6, y - 6, to.w + 12, to.h + 12, 30, PETAL_IN);
    Round(x - 3, y - 3, to.w + 6, to.h + 6, 27, SHAPE);
    for (int i = 0; i < COUNT; i++) {
        const auto b = Cell(i);
        const bool chosen = i == static_cast<int>(g_language);
        const float g = held(b) ? 3 : 0;
        Round(b.x + g, b.y + g, b.w - g * 2, b.h - g * 2, 24, chosen ? PRIMARY : CARD);
        g_script = i;
        Text(lang::LANGUAGES[i].name, b.x + 28, b.y + 46, 26, 450, chosen ? ON_PRIMARY : INK);
        g_script = g_language;
        if (chosen) DrawShape(tick, b.x + b.w - 58, b.y + 21, 32, 32, ON_PRIMARY);
    }
    g_fade = 1, g_down = 0;
}

// the language that was chosen in Leylak, or that of the console.
auto Language() -> size_t {
    int chosen{};
    if (auto f = std::fopen("sdmc:/config/sphaira/config.ini", "r")) {
        char line[256];
        while (std::fgets(line, sizeof(line), f)) std::sscanf(line, "leylak_language=%d", &chosen);
        std::fclose(f);
    }
    if (chosen > 0 && chosen <= static_cast<int>(std::size(lang::LANGUAGES))) return chosen - 1;
    u64 code{};
    if (R_SUCCEEDED(setInitialize())) {
        setGetSystemLanguage(&code);
        setExit();
    }
    char text[9]{};
    std::memcpy(text, &code, 8);
    std::string_view is{text};
    if (is == "zh-CN") is = "zh-Hans";
    if (is == "zh-TW") is = "zh-Hant";
    for (size_t i = 0; i < std::size(lang::LANGUAGES); i++) if (is.starts_with(lang::LANGUAGES[i].code)) return i;
    return 0;
}

enum class Outcome { None, Installed, Restored, Failed };

} // namespace

int main(int, char**) {
    socketInitializeDefault();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    romfsInit();
    plInitialize(PlServiceType_User);
    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    hidInitializeTouchScreen();

    SDL_Init(SDL_INIT_VIDEO);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    const auto window = SDL_CreateWindow("Leylak", 0, 0, 1920, 1080, 0);
    R = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    FT_Init_FreeType(&g_ft);
    FT_New_Face(g_ft, "romfs:/font.ttf", 0, &g_face);
    for (const auto type : {PlSharedFontType_Standard, PlSharedFontType_ChineseSimplified, PlSharedFontType_ExtChineseSimplified, PlSharedFontType_ChineseTraditional, PlSharedFontType_KO}) {
        PlFontData font;
        FT_Face face;
        if (R_SUCCEEDED(plGetSharedFontByType(&font, type)) && !FT_New_Memory_Face(g_ft, static_cast<const FT_Byte*>(font.address), font.size, 0, &face)) g_system.push_back(face);
    }
#ifdef TEST
    // the emulator has no signs of Asia.
    for (const auto path : {"sdmc:/config/rec/cjk1.ttc", "sdmc:/config/rec/cjk2.ttc"}) if (FT_Face face; !FT_New_Face(g_ft, path, 0, &face)) g_system.push_back(face);
#endif
    const auto cookie = [](int n, float a) {
        return Mask(640, 640, [=](float x, float y) { x -= 320, y -= 320; return std::hypot(x, y) <= 300 * (1 + a * std::cos(n * std::atan2(y, x))) / (1 + a); });
    };
    const auto shape_a = cookie(10, .06f), shape_b = cookie(7, .09f);

    g_language = g_script = Language();
    Picker picker;
    PadRepeater repeater;
    padRepeaterInitialize(&repeater, 20, 6);
    auto state = core::Look();
    core::Job job;
    std::thread worker;
    bool installing{};
    Outcome result{};
    core::Error error{};
    bool offline{};
    float open = state.active ? 1 : 0, speed{}, bloomed = -10, started{};
    int touched{};
    bool quit{};

#ifdef TEST
    struct Step { float at; std::string what; float x, y; };
    std::vector<Step> steps;
    if (auto f = std::fopen("sdmc:/config/rec/inst.txt", "r")) {
        char line[300], what[280];
        while (std::fgets(line, sizeof(line), f)) {
            Step s{};
            if (!std::strncmp(line, "url ", 4)) { line[std::strcspn(line, "\r\n")] = 0; core::SetUrl(line + 4); }
            else if (std::sscanf(line, "%f %279s %f %f", &s.at, what, &s.x, &s.y) >= 2) { s.what = what; steps.push_back(s); }
        }
        std::fclose(f);
    }
    float idle{};
#endif

    // asks once for the newest version, to know if there is something to update.
    std::string latest;
    std::atomic<bool> asked{}, stop{};
    std::thread asker([&] { latest = core::Latest(stop); asked = true; });

    float now{};
    const auto start = [&](bool install) {
        if (job.running || (!install && !state.backup.ok)) return;
        if (worker.joinable()) worker.join();
        installing = install;
        started = now;
        result = Outcome::None;
        job.progress = 0, job.error = {}, job.offline = false, job.done = false, job.running = true;
        appletLockExit();
        appletSetAutoSleepDisabled(true);
        worker = std::thread([&job, install] {
            install ? core::Install(job) : core::Restore(job);
            job.done = true;
        });
    };

    for (u64 frame = 0; appletMainLoop() && !quit; frame++) {
        now = frame / 60.f;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {}
        padUpdate(&pad);
#ifdef TEST
        // one short press, as the console would give it.
        static u64 press{};
        pad.buttons_cur |= press;
        press = 0;
#endif
        u64 down = padGetButtonsDown(&pad);
        constexpr u64 WAYS = HidNpadButton_AnyUp | HidNpadButton_AnyDown | HidNpadButton_AnyLeft | HidNpadButton_AnyRight;
        padRepeaterUpdate(&repeater, padGetButtons(&pad) & WAYS);
        down |= padRepeaterGetButtons(&repeater); // only what is held: the first press is not in it
        HidTouchScreenState touch{};
        hidGetTouchScreenStates(&touch, 1);
        static float tx{}, ty{};
        bool tap = !touch.count && touched;
        if (touch.count) tx = touch.touches[0].x, ty = touch.touches[0].y;
        touched = touch.count;

#ifdef TEST
        std::string shot;
        idle = job.running ? idle : idle + 1 / 60.f;
        if (!steps.empty() && steps[0].at <= (steps[0].what[0] == '=' ? now : idle)) {
            auto s = steps[0];
            if (s.what[0] == '=') s.what.erase(0, 1);
            steps.erase(steps.begin());
            idle = 0;
            if (s.what == "A") press = HidNpadButton_A;
            else if (s.what == "X") press = HidNpadButton_X;
            else if (s.what == "minus") press = HidNpadButton_Minus;
            else if (s.what == "B") press = HidNpadButton_B;
            else if (s.what == "up") press = HidNpadButton_Up;
            else if (s.what == "down") press = HidNpadButton_Down;
            else if (s.what == "left") press = HidNpadButton_Left;
            else if (s.what == "right") press = HidNpadButton_Right;
            else if (s.what == "plus") press = HidNpadButton_Plus;
            else if (s.what == "tap") tap = true, tx = s.x, ty = s.y;
            else shot = s.what;
        }
#endif

        // the flower takes its time, also when the work is done at once.
        if (job.running && job.done && (now - started > 1.5f || job.error != core::Error::None)) {
            worker.join();
            job.running = false;
            appletUnlockExit();
            appletSetAutoSleepDisabled(false);
            state = core::Look();
            error = job.error;
            offline = job.offline;
            result = error != core::Error::None ? Outcome::Failed : installing ? Outcome::Installed : Outcome::Restored;
            if (result == Outcome::Installed) bloomed = now;
        }

        const bool busy = job.running;
        // an update is only offered when the release is another one than what is here.
        const bool known = asked && !latest.empty();
        const bool update = known && state.active && (state.menu.version != latest || (state.leylak.ok && state.leylak.version != latest));
        const bool can_install = !state.active || update;
        const Button first{560, 452, 640, 68}, second{560, can_install ? 536.f : 452.f, 640, 68}, tongue{560, 650, 400, 48}, exit{980, 650, 220, 48};
        const auto on = [&](const Button& b) { return tx >= b.x && tx < b.x + b.w && ty >= b.y && ty < b.y + b.h; };
        const auto hit = [&](const Button& b) { return tap && on(b); };
        const auto held = [&](const Button& b) { return touch.count && !picker.open && on(b); };
        if (picker.open) {
            if (down & HidNpadButton_AnyUp) picker.Move(0, -1);
            if (down & HidNpadButton_AnyDown) picker.Move(0, 1);
            if (down & HidNpadButton_AnyLeft) picker.Move(-1, 0);
            if (down & HidNpadButton_AnyRight) picker.Move(1, 0);
            bool choose = down & HidNpadButton_A;
            for (int i = 0; i < Picker::COUNT; i++) if (hit(Picker::Cell(i))) picker.at = i, choose = true;
            if (choose) g_language = g_script = picker.at;
            if (choose || (down & (HidNpadButton_B | HidNpadButton_Minus)) || hit(Picker::BACK_TO) || (tap && !on(Picker::SHEET))) picker.open = false;
            else if (down & HidNpadButton_Plus) quit = true;
        } else if (!busy) {
            if (can_install && ((down & HidNpadButton_A) || hit(first))) start(true);
            else if (((down & HidNpadButton_X) || hit(second)) && state.backup.ok) start(false);
            else if ((down & HidNpadButton_Minus) || hit(tongue)) picker.Open();
            else if ((down & HidNpadButton_Plus) || hit(exit)) quit = true;
        }

        // a bud first, it opens while Leylak comes in and springs when it is there. it closes when Leylak goes.
        const float busy_for = now - started;
        const float to = !busy ? (state.active ? 1 : 0) : !installing ? 0 : busy_for < .35f ? 0 : std::min({.8f, .1f + job.progress * .75f, (busy_for - .35f) * .7f});
        speed += ((to - open) * 110 - speed * 9) / 60;
        open += speed / 60;

        SDL_SetRenderDrawColor(R, BACK.r, BACK.g, BACK.b, 255);
        SDL_RenderClear(R);
        Draw(shape_a, -160, 330, 560, 560, SHAPE, now * 4, {280, 280});
        Draw(shape_b, 1010, -180, 440, 440, SHAPE, -now * 5, {220, 220});

        Burst(shape_a, 280, 330, now - bloomed);
        Flower(280, 420, 1.75f, open + .012f * std::sin(now * 1.6f));
        Text("leylak", 280, 560, 58, 700, INK, Align::Center);

        std::string title, line;
        if (busy) {
            title = installing ? T(lang::Installing) : T(lang::GoingBack);
            line = !installing ? T(lang::PuttingBack)
                : job.progress < .75f ? T(lang::Getting)
                : T(lang::Keeping);
        } else if (result == Outcome::Failed) {
            title = T(lang::Failed);
            line = error == core::Error::NoLeylak ? T(lang::NoLeylak)
                : error == core::Error::Backup ? T(lang::NoBackup)
                : error == core::Error::NoBackup ? T(lang::NothingKept)
                : T(lang::NoWrite);
        } else if (result == Outcome::Installed) {
            title = T(lang::Ready);
            line = offline ? T(lang::UsedCopy)
                : T(lang::ReadyInfo);
        } else if (result == Outcome::Restored) {
            title = T(lang::Restored);
            line = T(lang::RestoredInfo);
        } else if (state.active) {
            title = T(lang::Active);
            line = update ? T(lang::ActiveInfo) : known ? T(lang::UpToDate) : "";
        } else {
            title = T(lang::Start);
            line = T(lang::StartInfo);
        }
        Text(title, 560, 170, Size(title, 640, 52, 700), 700, INK);
        Text(line, 560, 214, Size(line, 640, 24, 450), 450, SOFT);

        const auto row = [&](float y, const char* what, const std::string& value) {
            Text(what, 590, y, 21, 450, SOFT);
            Text(Fit(value, 330, 21, 450), 1170, y, 21, 450, INK, Align::Right);
        };
        Round(560, 252, 640, 168, 28, CARD);
        row(294, T(lang::DefaultMenu), Name(state.menu));
        row(343, T(lang::OnCard), state.leylak.ok ? state.leylak.version : "—");
        row(392, T(lang::Kept), Name(state.backup));

        if (busy) {
            Round(560, 474, 640, 24, 12, CARD);
            Round(560, 474, 24 + 616 * std::clamp<float>(job.progress, 0, 1), 24, 12, PRIMARY);
            Text(T(lang::DoNotTurnOff), 560, 536, 21, 450, SOFT);
        } else {
            if (can_install) Pill(first, "A", state.active ? T(lang::Update) : T(lang::MakeDefault), PRIMARY, ON_PRIMARY, held(first));
            if (state.backup.ok) Pill(second, "X", std::string{T(lang::GoBack)} + " " + Name(state.backup), SECOND, INK, held(second));
            Pill(tongue, "−", "Language", CARD, INK, held(tongue));
            Text(lang::LANGUAGES[g_language].name, tongue.x + tongue.w - 24, tongue.y + 31, 21, 450, SOFT, Align::Right);
            Pill(exit, "+", T(lang::Exit), CARD, INK, held(exit));
        }
        picker.Draw([&](const Button& b) { return touch.count && picker.open && on(b); });

#ifdef TEST
        if (!shot.empty()) {
            std::vector<u32> px(1920 * 1080);
            SDL_RenderReadPixels(R, nullptr, SDL_PIXELFORMAT_ABGR8888, px.data(), 1920 * 4);
            if (auto f = std::fopen(("sdmc:/config/rec/" + shot + ".raw").c_str(), "wb")) { std::fwrite(px.data(), 4, px.size(), f); std::fclose(f); }
        }
#endif
        SDL_RenderPresent(R);
    }

#ifdef TEST
    if (auto f = std::fopen("sdmc:/config/rec/inst.end", "w")) std::fclose(f);
#endif
    if (worker.joinable()) worker.join();
    stop = true;
    asker.join();
    for (const auto face : g_system) FT_Done_Face(face);
    FT_Done_Face(g_face);
    FT_Done_FreeType(g_ft);
    SDL_DestroyRenderer(R);
    SDL_DestroyWindow(window);
    SDL_Quit();
    plExit();
    romfsExit();
    curl_global_cleanup();
    socketExit();
    return 0;
}
