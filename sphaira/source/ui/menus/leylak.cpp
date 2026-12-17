#include "i18n.hpp"
#include "ui/menus/leylak_lang.hpp"
#include "title_info.hpp"
#include "image.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/leylak.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/media_player.hpp"
#include "ui/menus/file_picker.hpp"
#include "ui/menus/main_menu.hpp"
#include "ui/progress_box.hpp"
#include "download.hpp"
#include "ui/nvg_util.hpp"

#include "app.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "swkbd.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <yyjson.h>

namespace sphaira::ui::menu::homebrew {
using leylak_lang::Tr;
namespace {

constexpr float W = 1280, H = 720;
constexpr float PAGE_X = 44, PAGE_Y = 54, ROW_H = 158;
// from the top of a cell to its icon.
constexpr float ICON_Y = 8;
constexpr float DOCK_Y = 546, DOCK_H = 116, DOCK_SLOT = 126, DOCK_ICON = 94;
constexpr float DRAWER_Y = 138, DRAWER_TOP = 130, DRAWER_END = 666;
// the list of the settings.
constexpr float LIST_Y = 110, LIST_H = 68;
// what is open for a folder: six in a row, three rows.
constexpr float OPEN_W = 176, OPEN_H = 152;
// nothing that is read is smaller.
constexpr float SMALL = 18;
// the pages are smaller, and lower, while they are edited.
constexpr float EDIT_SCALE = .94f, EDIT_Y = 70;
constexpr int PAGE_ROWS = 3;
constexpr size_t DOCK_MAX = 6;
// the clocks of before. those of Mist are after them.
constexpr int CLOCKS = 9;
constexpr const char* FILES="@files";
constexpr const char* SETTINGS = "@settings";
// the sizes a folder may have, in cells.
constexpr int FOLDER_SIZES[][2]{{1, 1}, {2, 1}, {3, 1}, {4, 1}, {1, 2}, {2, 2}, {3, 2}, {4, 2}};
constexpr const char* LAYOUT_PATH = "/config/sphaira/leylak_layout.txt";

// cubic-bezier curves.
constexpr float EASE[]{.2f, .9f, .25f, 1.f};
constexpr float EASE_DRAWER[]{.2f, .9f, .25f, 1.02f};
constexpr float EASE_FOLDER[]{.2f, .9f, .25f, 1.06f};
constexpr float EASE_LOCK[]{.3f, .85f, .25f, 1.f};
constexpr float EASE_OUT[]{.05f, .7f, .1f, 1.f};
constexpr float EASE_BACK[]{.3f, 1.5f, .5f, 1.f};

// Material Icons (Apache License 2.0), the ones Android uses. 24 x 24.
namespace glyph {
// the rounded one of the material symbols, on their grid of 960.
constexpr auto GEAR = "M433-80q-27 0-46.5-18T363-142l-9-66q-13-5-24.5-12T307-235l-62 26q-25 11-50 2t-39-32l-47-82q-14-23-8-49t27-43l53-40q-1-7-1-13.5v-27q0-6.5 1-13.5l-53-40q-21-17-27-43t8-49l47-82q14-23 39-32t50 2l62 26q11-8 23-15t24-12l9-66q4-26 23.5-44t46.5-18h94q27 0 46.5 18t23.5 44l9 66q13 5 24.5 12t22.5 15l62-26q25-11 50-2t39 32l47 82q14 23 8 49t-27 43l-53 40q1 7 1 13.5v27q0 6.5-2 13.5l53 40q21 17 27 43t-8 49l-48 82q-14 23-39 32t-50-2l-60-26q-11 8-23 15t-24 12l-9 66q-4 26-23.5 44T527-80h-94zM482-340q58 0 99-41t41-99q0-58-41-99t-99-41q-59 0-99.5 41T342-480q0 58 40.5 99t99.5 41z";
constexpr auto POWER = "M13 3h-2v10h2V3zM17.83 5.17l-1.42 1.42C17.99 7.86 19 9.81 19 12c0 3.87-3.13 7-7 7s-7-3.13-7-7c0-2.19 1.01-4.14 2.58-5.42L6.17 5.17C4.23 6.82 3 9.26 3 12c0 4.97 4.03 9 9 9s9-4.03 9-9c0-2.74-1.23-5.18-3.17-6.83z";
constexpr auto RESTART = "M12 5V1L7 6l5 5V7c3.31 0 6 2.69 6 6s-2.69 6-6 6-6-2.69-6-6H4c0 4.42 3.58 8 8 8s8-3.58 8-8-3.58-8-8-8z";
constexpr auto LEAVE = "M17 7l-1.41 1.41L18.17 11H8v2h10.17l-2.58 2.58L17 17l5-5zM4 5h8V3H4c-1.1 0-2 .9-2 2v14c0 1.1.9 2 2 2h8v-2H4V5z";
constexpr auto EDIT = "M3 17.25V21h3.75L17.81 9.94l-3.75-3.75L3 17.25zM20.71 7.04c.39-.39.39-1.02 0-1.41l-2.34-2.34c-.39-.39-1.02-.39-1.41 0l-1.83 1.83 3.75 3.75 1.83-1.83z";
constexpr auto VOLUME = "M3 9v6h4l5 5V4L7 9H3zM16.5 12c0-1.77-1.02-3.29-2.5-4.03v8.05c1.48-.73 2.5-2.25 2.5-4.02zM14 3.23v2.06c2.89.86 5 3.54 5 6.71s-2.11 5.85-5 6.71v2.06c4.01-.91 7-4.49 7-8.77s-2.99-7.86-7-8.77z";
constexpr auto MUTED = "M16.5 12c0-1.77-1.02-3.29-2.5-4.03v2.21l2.45 2.45c.03-.2.05-.41.05-.63zM19 12c0 .94-.2 1.82-.54 2.64l1.51 1.51C20.63 14.91 21 13.5 21 12c0-4.28-2.99-7.86-7-8.77v2.06c2.89.86 5 3.54 5 6.71zM4.27 3L3 4.27 7.73 9H3v6h4l5 5v-6.73l4.25 4.25c-.67.52-1.42.93-2.25 1.18v2.06c1.38-.31 2.63-.95 3.69-1.81L19.73 21 21 19.73l-9-9L4.27 3zM12 4L9.91 6.09 12 8.18V4z";
constexpr auto AIRPLANE = "M21 16v-2l-8-5V3.5c0-.83-.67-1.5-1.5-1.5S10 2.67 10 3.5V9l-8 5v2l8-2.5V19l-2 1.5V22l3.5-1 3.5 1v-1.5L13 19v-5.5l8 2.5z";
constexpr auto VIBRATION = "M0 15h2V9H0v6zM3 17h2V7H3v10zM22 9v6h2V9h-2zM19 17h2V7h-2v10zM16.5 3h-9C6.67 3 6 3.67 6 4.5v15c0 .83.67 1.5 1.5 1.5h9c.83 0 1.5-.67 1.5-1.5v-15c0-.83-.67-1.5-1.5-1.5zM16 19H8V5h8v14z";
constexpr auto AUTO = "M10.85 12.65h2.3L12 9l-1.15 3.65zM20 8.69V4h-4.69L12 .69 8.69 4H4v4.69L.69 12 4 15.31V20h4.69L12 23.31 15.31 20H20v-4.69L23.31 12 20 8.69zM14.3 16l-.7-2h-3.2l-.7 2H7.8L11 7h2l3.2 9h-1.9z";
constexpr auto GESTURE = "M9 11.24V7.5C9 6.12 10.12 5 11.5 5S14 6.12 14 7.5v3.74c1.21-.81 2-2.18 2-3.74C16 5.01 13.99 3 11.5 3S7 5.01 7 7.5c0 1.56.79 2.93 2 3.74zM18.84 15.87l-4.54-2.26c-.17-.07-.35-.11-.54-.11H13v-6c0-.83-.67-1.5-1.5-1.5S10 6.67 10 7.5v10.74l-3.43-.72c-.08-.01-.15-.03-.24-.03-.31 0-.59.13-.79.33l-.79.8 4.94 4.94c.27.27.65.44 1.06.44h6.79c.75 0 1.33-.55 1.44-1.28l.75-5.27c.01-.07.02-.14.02-.2 0-.62-.38-1.16-.91-1.38z";
constexpr auto WIFI = "M1 9l2 2c4.97-4.97 13.03-4.97 18 0l2-2C16.93 2.93 7.08 2.93 1 9zM9 17l3 3 3-3c-1.65-1.66-4.34-1.66-6 0zM5 13l2 2c2.76-2.76 7.24-2.76 10 0l2-2C15.14 9.14 8.87 9.14 5 13z";
constexpr auto APPS = "M4 8h4V4H4v4zM10 20h4v-4h-4v4zM4 20h4v-4H4v4zM4 14h4v-4H4v4zM10 14h4v-4h-4v4zM16 4v4h4V4h-4zM10 8h4V4h-4v4zM16 14h4v-4h-4v4zM16 20h4v-4h-4v4z";
constexpr auto BATTERY = "M15.67 4H14V2h-4v2H8.33C7.6 4 7 4.6 7 5.33v15.33C7 21.4 7.6 22 8.33 22h7.33c.74 0 1.34-.6 1.34-1.33V5.33C17 4.6 16.4 4 15.67 4z";
constexpr auto STORAGE = "M2 20h20v-4H2v4zM4 17h2v2H4v-2zM2 4v4h20V4H2zM6 7H4V5h2v2zM2 14h20v-4H2v4zM4 11h2v2H4v-2z";
constexpr auto DISPLAY = "M20 15.31L23.31 12 20 8.69V4h-4.69L12 .69 8.69 4H4v4.69L.69 12 4 15.31V20h4.69L12 23.31 15.31 20H20v-4.69zM12 18V6c3.31 0 6 2.69 6 6s-2.69 6-6 6z";
constexpr auto PALETTE = "M12 3c-4.97 0-9 4.03-9 9s4.03 9 9 9c.83 0 1.5-.67 1.5-1.5 0-.39-.15-.74-.39-1.01-.23-.26-.38-.61-.38-.99 0-.83.67-1.5 1.5-1.5H16c2.76 0 5-2.24 5-5 0-4.42-4.03-8-9-8zM6.5 12c-.83 0-1.5-.67-1.5-1.5S5.67 9 6.5 9 8 9.67 8 10.5 7.33 12 6.5 12zM9.5 8C8.67 8 8 7.33 8 6.5S8.67 5 9.5 5s1.5.67 1.5 1.5S10.33 8 9.5 8zM14.5 8c-.83 0-1.5-.67-1.5-1.5S13.67 5 14.5 5s1.5.67 1.5 1.5S15.33 8 14.5 8zM17.5 12c-.83 0-1.5-.67-1.5-1.5S16.67 9 17.5 9s1.5.67 1.5 1.5-.67 1.5-1.5 1.5z";
constexpr auto HOME = "M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z";
constexpr auto LOCK = "M18 8h-1V6c0-2.76-2.24-5-5-5S7 3.24 7 6v2H6c-1.1 0-2 .9-2 2v10c0 1.1.9 2 2 2h12c1.1 0 2-.9 2-2V10c0-1.1-.9-2-2-2zM12 17c-1.1 0-2-.9-2-2s.9-2 2-2 2 .9 2 2-.9 2-2 2zM15.1 8H8.9V6c0-1.71 1.39-3.1 3.1-3.1 1.71 0 3.1 1.39 3.1 3.1v2z";
constexpr auto ABOUT = "M12 2C6.48 2 2 6.48 2 12s4.48 10 10 10 10-4.48 10-10S17.52 2 12 2zM13 17h-2v-6h2v6zM13 9h-2V7h2v2z";
constexpr auto SEARCH = "M15.5 14h-.79l-.28-.27C15.41 12.59 16 11.11 16 9.5 16 5.91 13.09 3 9.5 3S3 5.91 3 9.5 5.91 16 9.5 16c1.61 0 3.09-.59 4.23-1.57l.27.28v.79l5 4.99L20.49 19l-4.99-5zM9.5 14C7.01 14 5 11.99 5 9.5S7.01 5 9.5 5 14 7.01 14 9.5 11.99 14 9.5 14z";
constexpr auto BACK = "M20 11H7.83l5.59-5.59L12 4l-8 8 8 8 1.41-1.41L7.83 13H20v-2z";
constexpr auto FOLDER = "M10 4H4c-1.1 0-1.99.9-1.99 2L2 18c0 1.1.9 2 2 2h16c1.1 0 2-.9 2-2V8c0-1.1-.9-2-2-2h-8l-2-2z";
constexpr auto TRASH = "M6 19c0 1.1.9 2 2 2h8c1.1 0 2-.9 2-2V7H6v12zM19 4h-3.5l-1-1h-5l-1 1H5v2h14V4z";
constexpr auto RESIZE = "M21 11V3h-8l3.29 3.29-10 10L3 13v8h8l-3.29-3.29 10-10L21 11z";
constexpr auto SORT = "M3 18h6v-2H3v2zM3 6v2h18V6H3zM3 13h12v-2H3v2z";
constexpr auto DONE = "M9 16.17L4.83 12l-1.42 1.41L9 19 21 7l-1.41-1.41z";
constexpr auto PERSON = "M12 12c2.21 0 4-1.79 4-4s-1.79-4-4-4-4 1.79-4 4 1.79 4 4 4zM12 14c-2.67 0-8 1.34-8 4v2h16v-2c0-2.66-5.33-4-8-4z";
constexpr auto TODAY = "M19 3h-1V1h-2v2H8V1H6v2H5c-1.11 0-1.99.9-1.99 2L3 19c0 1.1.89 2 2 2h14c1.1 0 2-.9 2-2V5c0-1.1-.9-2-2-2zM19 19H5V8h14v11zM7 10h5v5H7z";
constexpr auto CLOCK = "M11.99 2C6.47 2 2 6.48 2 12s4.47 10 9.99 10C17.52 22 22 17.52 22 12S17.52 2 11.99 2zM12 20c-4.42 0-8-3.58-8-8s3.58-8 8-8 8 3.58 8 8-3.58 8-8 8zM12.5 7H11v6l5.25 3.15.75-1.23-4.5-2.67z";
constexpr auto NIGHT = "M12 3c-4.97 0-9 4.03-9 9s4.03 9 9 9 9-4.03 9-9c0-.46-.04-.92-.1-1.36-.98 1.37-2.58 2.26-4.4 2.26-2.98 0-5.4-2.42-5.4-5.4 0-1.81.89-3.42 2.26-4.4-.44-.06-.9-.1-1.36-.1z";
constexpr auto PLAY = "M8 5v14l11-7z";
constexpr auto PAUSE = "M6 19h4V5H6v14zM14 5v14h4V5h-4z";
constexpr auto DOCK = "M8 23h8v-2H8v2zM16 1.01L8 1c-1.1 0-2 .9-2 2v14c0 1.1.9 2 2 2h8c1.1 0 2-.9 2-2V3c0-1.1-.9-1.99-2-1.99zM16 15H8V5h8v10z";
} // namespace glyph

// how an app opens.
enum : int { Pixel, Ios, OneUi, ColorOs, Miui12, Miui11 };
enum : int { Net, Apps, Power, Storage, Screen, Sound, Style, Home, Language, Gestures, About };

struct Category {
    const char* title;
    const char* info;
    const char* glyph;
    float hue;
};

const Category CATEGORIES[]{
    {"Ağ ve internet", "Wi-Fi, Ethernet, uçak modu", glyph::WIFI, 270},
    {"Uygulamalar", "Uygulamalar ve oyunlar", glyph::APPS, 60},
    {"Pil", "Şarj durumu", glyph::BATTERY, 145},
    {"Depolama", "microSD ve sistem belleği", glyph::STORAGE, 310},
    {"Ekran", "Parlaklık, tema, animasyonlar", glyph::DISPLAY, 85},
    {"Ses ve titreşim", "Ses düzeyi, dokunma hissi", glyph::VOLUME, 345},
    {"Duvar kağıdı ve stil", "Kilit ekranı, renkler, simgeler", glyph::PALETTE, 5},
    {"Ana ekran", "Çekmece, ızgara", glyph::HOME, 220},
    {"Dil", "Menü dili", glyph::ABOUT, 30},
    {"Hareketler", "Geri, durum çubuğu", glyph::GESTURE, 285},
    {"Cihaz hakkında", "Sürüm, güncelleme", glyph::ABOUT, 250},
};
constexpr int CATEGORY_COUNT = std::size(CATEGORIES);

auto Now() -> double {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

auto Clamp(float v) -> float {
    return std::clamp(v, 0.f, 1.f);
}

auto Lerp(float a, float b, float t) -> float {
    return a + (b - a) * t;
}

auto White(float alpha = 1.f) -> NVGcolor {
    return nvgRGBAf(1, 1, 1, alpha);
}

// the y of a css cubic-bezier at the time t.
auto Bezier(const float* e, float t) -> float {
    if (t <= 0) return 0;
    if (t >= 1) return 1;
    const auto at = [](float a, float b, float s) {
        const float i = 1 - s;
        return 3 * i * i * s * a + 3 * i * s * s * b + s * s * s;
    };
    float low = 0, high = 1, s = t;
    for (int i = 0; i < 14; i++) {
        (at(e[0], e[2], s) < t ? low : high) = s;
        s = (low + high) / 2;
    }
    return at(e[1], e[3], s);
}

// lower case without accents, so that a search finds "Çanta" by "canta".
auto Fold(const std::string& in) -> std::string {
    static const std::pair<const char*, char> letters[]{
        {"ç", 'c'}, {"Ç", 'c'}, {"ğ", 'g'}, {"Ğ", 'g'}, {"ı", 'i'}, {"İ", 'i'},
        {"ö", 'o'}, {"Ö", 'o'}, {"ş", 's'}, {"Ş", 's'}, {"ü", 'u'}, {"Ü", 'u'},
    };
    std::string out;
    for (size_t i = 0; i < in.size();) {
        const auto found = std::ranges::find_if(letters, [&](const auto& l) { return !in.compare(i, 2, l.first); });
        if (found != std::end(letters)) {
            out += found->second;
            i += 2;
        } else {
            out += static_cast<char>(std::tolower(static_cast<unsigned char>(in[i++])));
        }
    }
    return out;
}

auto Hue(const NVGcolor& c) -> float {
    const float high = std::max({c.r, c.g, c.b}), low = std::min({c.r, c.g, c.b}), d = high - low;
    if (d < .12f) return 400 + (1 - high) * 50;
    const float h = high == c.r ? std::fmod((c.g - c.b) / d, 6.f) : high == c.g ? (c.b - c.r) / d + 2 : (c.r - c.g) / d + 4;
    return std::fmod(h * 60 + 360, 360.f);
}

const char* const MONTHS[]{"Ocak", "Şubat", "Mart", "Nisan", "Mayıs", "Haziran", "Temmuz", "Ağustos", "Eylül", "Ekim", "Kasım", "Aralık"};
const char* const DAYS[]{"Pazar", "Pazartesi", "Salı", "Çarşamba", "Perşembe", "Cuma", "Cumartesi"};
const char* const MONTHS_EN[]{"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
const char* const DAYS_EN[]{"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

auto TimeText(const tm& t) -> std::string {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", t.tm_hour, t.tm_min);
    return buf;
}

auto DateText(const tm& t) -> std::string {
    if (!leylak_lang::Turkish()) {
        return std::string{DAYS_EN[std::clamp(t.tm_wday, 0, 6)]} + ", " + MONTHS_EN[std::clamp(t.tm_mon, 0, 11)] + " " + std::to_string(t.tm_mday);
    }
    return std::to_string(t.tm_mday) + " " + MONTHS[std::clamp(t.tm_mon, 0, 11)] + " " + DAYS[std::clamp(t.tm_wday, 0, 6)];
}

auto SizeText(s64 free) -> std::string {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f GB boş", free / 1073741824.0);
    return buf;
}

auto SizeText(s64 free, s64 total) -> std::string {
    if (total <= 1) return "Bilgi alınamadı";
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%.1f GB boş / %.1f GB", free / 1073741824.0, total / 1073741824.0);
    return buf;
}

} // namespace

// ---------------------------------------------------------------- helpers

auto Launcher::Tween::Get(double now) const -> float {
    if (time <= 0 || now >= start + time) {
        return to;
    }
    return from + (to - from) * Bezier(curve, float((now - start) / time));
}

void Launcher::Tween::To(float v, double now, float seconds, const float* ease) {
    from = Get(now);
    to = v;
    start = now;
    time = seconds;
    curve = ease;
}

Launcher::Layer::Layer(Launcher& owner, float alpha) : m_owner{owner}, m_previous{owner.m_alpha} {
    nvgSave(owner.m_vg);
    owner.m_alpha *= Clamp(alpha);
    nvgGlobalAlpha(owner.m_vg, owner.m_alpha);
}

Launcher::Layer::~Layer() {
    nvgRestore(m_owner.m_vg);
    m_owner.m_alpha = m_previous;
}

Launcher::Launcher(Menu& menu) : m_menu{menu} {
    m_has_battery = R_SUCCEEDED(psmInitialize());
    m_now = m_last = Now();
    m_lock.Set(1);
    ScanWalls();
}

Launcher::~Launcher() {
    const auto vg = App::GetVg();
    for(auto& [_,image]:m_small_icons)if(image>0)nvgDeleteImage(vg,image);
    for(auto [_,image]:m_covers) if(image>0)nvgDeleteImage(vg,image);
    if(m_titles_init)title::Exit();
    for (const int image : {m_wall_image, m_face_image, m_faces_image}) if (image > 0) nvgDeleteImage(vg, image);
    for (const auto& [_, image] : m_wall_thumbs) if (image > 0) nvgDeleteImage(vg, image);
    if (m_has_battery) {
        psmExit();
    }
}

auto Launcher::Speed() -> float {
    static constexpr float speeds[]{.5f, 1, 2, 4};
    return speeds[std::clamp<long>(m_speed.Get(), 0, 3)];
}

auto Launcher::LockSpeed() -> float {
    static constexpr float speeds[]{.5f, 1, 2, 4};
    return speeds[std::clamp<long>(m_lock_speed.Get(), 0, 3)];
}

void Launcher::Say(const std::string& text) {
    m_message = Tr(text);
    m_island.To(1, m_now, .5f, EASE_BACK);
    m_island_end = m_now + 1.9;
}

// ---------------------------------------------------------------- model

auto Launcher::Find(const std::string& id) -> NroEntry* {
    const auto it = m_index.find(id);
    if (it == m_index.end() || it->second >= m_menu.m_entries_current.size()) {
        return nullptr;
    }
    return &m_menu.GetEntry(it->second);
}

auto Launcher::IsValid(const std::string& id) -> bool {
    return id == FILES || id == SETTINGS || m_index.contains(id);
}

auto Launcher::Name(const std::string& id) -> std::string {
    if(id==FILES) return Tr("Dosyalar");
    if (id == SETTINGS) {
        return Tr("Ayarlar");
    }
    const auto e = Find(id);
    return e ? e->GetName() : "";
}

void Launcher::OnIcon(const fs::FsPath& path, const ImageResult& image) {
    // Pre-filter at thumbnail size even on renderers without mipmap generation.
    if(image.w>=64 && image.h>=64 && (m_small_icons.size()<128 || m_small_icons.contains(path.s))){
        auto small=ImageResize(image.data,image.w,image.h,64,64);
        if(!small.data.empty()){
            // Restore fine edges lost to downsampling without changing alpha.
            const bool folderIcon=std::ranges::any_of(m_folders,[&](const auto& kv){return std::ranges::contains(kv.second.apps,std::string(path.s));});
            const auto src=small.data;
            for(int y=1;folderIcon && y<63;++y) for(int x=1;x<63;++x) for(int c=0;c<3;++c){
                const int k=(y*64+x)*4+c;
                const int delta=4*src[k]-src[k-4]-src[k+4]-src[k-256]-src[k+256];
                small.data[k]=u8(std::clamp(int(src[k])+std::clamp(delta/7,-17,17),0,255));
            }
            auto& icon=m_small_icons[path.s];
            if(icon>0)nvgDeleteImage(App::GetVg(),icon);
            icon=nvgCreateImageRGBA(App::GetVg(),64,64,0,small.data.data());
        }
    }
    // the average, where the colourful pixels count more.
    double r = 0, g = 0, b = 0, sum = 0;
    for (size_t i = 0; i + 3 < image.data.size(); i += 4 * 37) {
        const float pr = image.data[i], pg = image.data[i + 1], pb = image.data[i + 2];
        const float weight = 6 + std::max({pr, pg, pb}) - std::min({pr, pg, pb});
        r += pr * weight; g += pg * weight; b += pb * weight; sum += weight;
    }
    if (sum > 0) {
        m_colours[path.s] = nvgRGBf(r / sum / 255, g / sum / 255, b / sum / 255);
    }
}

auto Launcher::Colours(const std::string& id) -> std::pair<NVGcolor, NVGcolor> {
    if (id == SETTINGS) {
        return {m_theme.primary_box, m_theme.primary_box};
    }
    const auto it = m_colours.find(id);
    const auto c = it == m_colours.end() ? nvgRGB(92, 96, 120) : it->second;
    return {nvgLerpRGBA(c, White(), .18f), nvgLerpRGBA(c, nvgRGB(0, 0, 0), .35f)};
}

void Launcher::OnEntriesChanged() {
    m_index.clear();
    for (u32 i = 0; i < m_menu.m_entries_current.size(); i++) {
        m_index.emplace(m_menu.GetEntry(i).path.s, i);
    }

    m_sorted_apps.clear();
    for(const auto& [id,index]:m_index) m_sorted_apps.push_back(id);
    std::sort(m_sorted_apps.begin(),m_sorted_apps.end(),[this](const auto& a,const auto& b){
        return Fold(Name(a))<Fold(Name(b));
    });
    if(!m_info_id.empty() && !Find(m_info_id)) AppDetails("");
    const auto first = !m_loaded;
    if (first) {
        m_loaded = true;
        Load();
    }
    Rebuild();
    RebuildDrawer();

    if (!first) {
        return;
    }

    // back from a homebrew: its window closes into its icon.
    m_now = Now();
    const std::string last = m_last_app.Get();
    if (!last.empty()) {
        m_last_app.Set("");
    }
    if (!last.empty() && IsValid(last)) {
        for (const auto& cell : m_cells) {
            const bool inside = cell.item.kind == Kind::Folder && std::ranges::contains(m_folders[cell.item.id].apps, last);
            if (!cell.dock && (cell.item.id == last || inside)) {
                m_page = cell.page;
                m_scroll = m_page;
                m_focus = cell.key;
                break;
            }
        }
        Window w{};
        w.id = last;
        w.cur = w.from = w.to = {0, 0, W, H, 0};
        w.fixed_splash = true;
        m_windows.emplace_back(w);
        m_away.Set(1);
        m_away.To(0, m_now, .52f * Speed(), EASE);
        CloseWindow(last);
    } else if (!m_lock_start.Get()) {
        m_locked = true;
        m_lock_cover = false;
        m_lock.Set(0);
    } else {
        m_cascade = m_now;
    }
}

void Launcher::SetDefaultLayout() {
    m_pages.assign(1, {});
    m_dock.clear();
    m_folders.clear();

    std::vector<std::string> apps;
    for (u32 i = 0; i < m_menu.m_entries_current.size(); i++) {
        const auto& e = m_menu.GetEntry(i);
        // the favourites of before are in the dock.
        if (e.has_star.value_or(false) && m_dock.size() < DOCK_MAX) {
            m_dock.emplace_back(e.path.s);
        } else {
            apps.emplace_back(e.path.s);
        }
    }
    while (m_dock.size() < 4 && !apps.empty()) {
        m_dock.emplace_back(apps.front());
        apps.erase(apps.begin());
    }

    auto& page = m_pages.front();
    page.push_back({Kind::Clock, "clock"});
    page.push_back({Kind::App, SETTINGS});
    for (const auto& app : apps) {
        if (int(page.size()) >= Columns() * PAGE_ROWS - 7) break;
        page.push_back({Kind::App, app});
    }
}

void Launcher::Load() {
    m_pages.clear();
    m_dock.clear();
    m_folders.clear();

    std::vector<u8> data;
    if (R_FAILED(fs::FsNativeSd().read_entire_file(LAYOUT_PATH, data)) || data.empty()) {
        SetDefaultLayout();
        return;
    }

    std::istringstream in{std::string(data.begin(), data.end())};
    std::string line, folder;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto space = line.find(' ');
        const auto word = line.substr(0, space);
        const auto value = space == std::string::npos ? std::string{} : line.substr(space + 1);
        if (word == "page") {
            m_pages.emplace_back();
        } else if (word == "dock" && !value.empty()) {
            m_dock.emplace_back(value);
        } else if (word == "group" && !value.empty()) {
            folder = value;
            m_folders[folder];
        } else if (word == "name" && !folder.empty()) {
            m_folders[folder].name = value;
        } else if (word == "size" && !folder.empty()) {
            auto& f = m_folders[folder];
            if (std::sscanf(value.c_str(), "%d %d", &f.w, &f.h) != 2) f.w = f.h = 2;
            f.w = std::clamp(f.w, 1, 4);
            f.h = std::clamp(f.h, 1, 2);
        } else if (word == "in" && !value.empty() && !folder.empty()) {
            m_folders[folder].apps.emplace_back(value);
        } else if (!m_pages.empty() && word == "clock") {
            m_pages.back().push_back({Kind::Clock, "clock"});
        } else if (!m_pages.empty() && !value.empty() && (word == "app" || word == "folder")) {
            m_pages.back().push_back({word == "app" ? Kind::App : Kind::Folder, value});
        }
    }
    if (m_pages.empty()) {
        SetDefaultLayout();
    }
}

void Launcher::Save() {
    std::string out;
    for (const auto& page : m_pages) {
        out += "page\n";
        for (const auto& item : page) {
            out += item.kind == Kind::App ? "app " + item.id : item.kind == Kind::Folder ? "folder " + item.id : std::string{"clock"};
            out += "\n";
        }
    }
    for (const auto& app : m_dock) {
        out += "dock " + app + "\n";
    }
    for (const auto& [id, folder] : m_folders) {
        out += "group " + id + "\nname " + folder.name + "\nsize " + std::to_string(folder.w) + " " + std::to_string(folder.h) + "\n";
        for (const auto& app : folder.apps) {
            out += "in " + app + "\n";
        }
    }
    const auto data = reinterpret_cast<const u8*>(out.data());
    if (R_FAILED(fs::FsNativeSd().write_entire_file(LAYOUT_PATH, {data, out.size()}))) {
        Say("Ana ekran düzeni kaydedilemedi");
    }
}

// drops what is gone, and places the items on the grid of each page.
void Launcher::Rebuild() {
    m_cells.clear();
    if (!m_index.empty()) {
        const auto gone = [this](const std::string& id) { return !IsValid(id); };
        std::erase_if(m_dock, gone);
        for (auto& [_, folder] : m_folders) std::erase_if(folder.apps, gone);
        for(auto& page:m_pages) for(auto& item:page) {
            if(item.kind!=Kind::Folder) continue;
            auto it=m_folders.find(item.id);
            if(it==m_folders.end() || it->second.apps.size()>1) continue;
            if(m_folder==item.id) { m_folder.clear(); m_folder_tween.Set(0); m_folder_focus=0; }
            if(!it->second.apps.empty()) {
                item=Item{Kind::App,it->second.apps.front()};
                it->second.apps.clear();
            }
        }
        std::erase_if(m_folders, [](const auto& f) { return f.second.apps.empty(); });
        for (auto& page : m_pages) {
            std::erase_if(page, [&](const Item& item) {
                return item.kind == Kind::App ? gone(item.id) : item.kind == Kind::Folder && !m_folders.contains(item.id);
            });
        }
        if (m_pages.empty()) m_pages.emplace_back();
        if(!m_files_added.Get()) {
            if(!IsOnHome(FILES)) m_pages.front().insert(m_pages.front().begin(),Item{Kind::App,FILES});
            m_files_added.Set(1);
            Save();
        }
        if (m_drawer_mode.Get()) {
            for (u32 i = 0; i < m_menu.m_entries_current.size(); i++) {
                const std::string id = m_menu.GetEntry(i).path.s;
                if (!IsOnHome(id)) m_pages.back().push_back({Kind::App, id});
            }
            if (!IsOnHome(SETTINGS)) m_pages.back().push_back({Kind::App, SETTINGS});
        }
    }

    const int cols = Columns();
    const float cell_w = (W - PAGE_X * 2) / cols;
    const float size = IconSize();
    std::vector<std::vector<Item>> out;
    std::vector<Item> carry;
    const auto place = [&](const std::vector<Item>& items) {
        std::vector<bool> used(cols * PAGE_ROWS);
        std::vector<Item> page;
        carry.clear();
        for (const auto& item : items) {
            const auto folder = item.kind == Kind::Folder ? &m_folders[item.id] : nullptr;
            const int w = item.kind == Kind::App ? 1 : folder ? std::clamp(folder->w, 1, 4) : 4;
            const int h = item.kind == Kind::App ? 1 : folder ? std::clamp(folder->h, 1, 2) : 2;
            bool placed = false;
            for (int at = 0; at < cols * PAGE_ROWS && !placed; at++) {
                const int c = at % cols, r = at / cols;
                bool fits = c + w <= cols && r + h <= PAGE_ROWS;
                for (int i = 0; fits && i < w * h; i++) fits = !used[(r + i / w) * cols + c + i % w];
                if (!fits) continue;
                for (int i = 0; i < w * h; i++) used[(r + i / w) * cols + c + i % w] = true;
                placed = true;

                Cell cell{item, (item.kind == Kind::App ? "a:" : item.kind == Kind::Folder ? "f:" : "w:") + item.id, int(out.size())};
                cell.box = {PAGE_X + c * cell_w, PAGE_Y + r * ROW_H, cell_w * w, ROW_H * h};
                const auto& b = cell.box;
                if (item.kind == Kind::App) {
                    cell.icon = {b.x + (b.w - size) / 2, b.y + ICON_Y, size, size, IconRadius(size)};
                } else if (item.kind == Kind::Folder) {
                    // from the first icon it is over to the last.
                    const float side = (cell_w - size) / 2;
                    cell.icon = {b.x + side, b.y + ICON_Y, b.w - side * 2, size + ROW_H * (h - 1), w * h == 1 ? std::min(IconRadius(size), size * .4f) : 36};
                } else {
                    cell.icon = {b.x + 14, b.y + ICON_Y, b.w - 28, b.h - 26, 44};
                }
                m_cells.emplace_back(cell);
            }
            if (placed) page.emplace_back(item);
            else carry.emplace_back(item);
        }
        out.emplace_back(std::move(page));
    };
    for (const auto& page : m_pages) {
        auto items = carry;
        items.insert(items.end(), page.begin(), page.end());
        place(items);
    }
    while (!carry.empty()) place(std::vector<Item>(carry));
    for (size_t i = out.size(); i-- > 1;) {
        if (!out[i].empty()) continue;
        out.erase(out.begin() + i);
        for (auto& cell : m_cells) if (cell.page > int(i)) cell.page--;
    }
    m_page_count = std::max<int>(1, out.size());
    if (!m_index.empty()) m_pages = std::move(out);

    const float slot = DOCK_SLOT, start = W / 2 - slot * m_dock.size() / 2;
    for (size_t i = 0; i < m_dock.size(); i++) {
        Cell cell{{Kind::App, m_dock[i]}, "d:" + m_dock[i], 0, true};
        cell.box = {start + slot * i, DOCK_Y, slot, DOCK_H};
        cell.icon = {cell.box.x + (slot - DOCK_ICON) / 2, DOCK_Y + (DOCK_H - DOCK_ICON) / 2, DOCK_ICON, DOCK_ICON, IconRadius(DOCK_ICON)};
        m_cells.emplace_back(cell);
    }

    m_page = std::clamp(m_page, 0, m_page_count - 1);
    if (!FindCell(m_focus)) {
        m_focus.clear();
        for (const auto& cell : m_cells) {
            if (cell.dock || cell.page == m_page) {
                m_focus = cell.key;
                break;
            }
        }
    }
    std::erase_if(m_selected, [this](const auto& key) { return !FindCell(key); });
    if (!m_folder.empty() && !m_folders.contains(m_folder)) m_folder.clear();
    m_folder_focus = 0;
}

void Launcher::RebuildDrawer() {
    m_drawer_items.clear();
    const auto query = Fold(m_query);
    const auto match = [&](const std::string& id) { return Fold(Name(id)).contains(query); };
    for (u32 i = 0; i < m_menu.m_entries_current.size(); i++) {
        const std::string id = m_menu.GetEntry(i).path.s;
        if (match(id)) m_drawer_items.emplace_back(id);
    }
    // the two of the menu itself go where their names belong, if the list is by name, and else to its front.
    const auto sort = m_menu.m_sort.Get();
    const bool by_name = sort == SortType_Alphabetical || sort == SortType_AlphabeticalStar;
    const bool down = m_menu.m_order.Get() == OrderType_Descending;
    for (const std::string own : {FILES, SETTINGS}) {
        if (!match(own)) continue;
        auto at = m_drawer_items.begin();
        if (by_name) {
            const auto name = Fold(Name(own));
            at = std::ranges::find_if(m_drawer_items, [&](const auto& id) {
                return down ? Fold(Name(id)) > name : Fold(Name(id)) < name;
            });
        }
        m_drawer_items.insert(at, own);
    }
    m_drawer_focus = std::clamp<int>(m_drawer_focus, 0, std::max<int>(0, m_drawer_items.size() - 1));
}

auto Launcher::FindCell(const std::string& key) -> const Cell* {
    const auto it = std::ranges::find(m_cells, key, &Cell::key);
    return it == m_cells.end() ? nullptr : &*it;
}

auto Launcher::IsOnHome(const std::string& id) const -> bool {
    if (std::ranges::contains(m_dock, id)) return true;
    for (const auto& [_, folder] : m_folders) {
        if (std::ranges::contains(folder.apps, id)) return true;
    }
    for (const auto& page : m_pages) {
        for (const auto& item : page) if (item.kind == Kind::App && item.id == id) return true;
    }
    return false;
}

void Launcher::RemoveFromHome(const std::string& id) {
    std::erase(m_dock, id);
    for (auto& [_, folder] : m_folders) std::erase(folder.apps, id);
    for (auto& page : m_pages) {
        std::erase_if(page, [&](const Item& item) { return item.kind == Kind::App && item.id == id; });
    }
}

void Launcher::ToggleHome(const std::string& id) {
    if (m_drawer_mode.Get()) {
        Say("Çekmecesiz modda hepsi ana ekranda");
        return;
    }
    const bool remove = IsOnHome(id);
    if (remove) {
        RemoveFromHome(id);
    } else {
        m_pages[std::clamp<int>(m_page, 0, m_pages.size() - 1)].push_back({Kind::App, id});
    }
    Rebuild();
    Save();
    Say(remove ? "Ana ekrandan kaldırıldı" : "Ana ekrana eklendi");
}

// ---------------------------------------------------------------- edit mode

void Launcher::SetEdit(bool enable) {
    if (m_edit == enable) return;
    m_edit = enable;
    m_selected.clear();
    m_edit_tween.To(enable, m_now, .46f * Speed(), EASE);
}

void Launcher::ToggleSelected(const Cell& cell) {
    if (cell.item.kind == Kind::Clock) {
        Say("Saat için Saat düğmesini kullan");
    } else if (!m_selected.erase(cell.key)) {
        m_selected.insert(cell.key);
    }
}

void Launcher::Group() {
    if (m_selected.size() < 2) {
        Say("Gruplamak için en az 2 öğe seç");
        return;
    }
    // the first folder gets the rest, or a new one where the first item was.
    std::string target;
    std::vector<std::string> apps;
    int page = -1;
    size_t at = 0;
    for (const auto& cell : m_cells) {
        if (!m_selected.contains(cell.key)) continue;
        if (page < 0 && !cell.dock) {
            page = cell.page;
            at = std::ranges::find(m_pages[page], cell.item.id, &Item::id) - m_pages[page].begin();
        }
        if (cell.item.kind == Kind::App) {
            if (!std::ranges::contains(apps, cell.item.id)) apps.emplace_back(cell.item.id);
        } else if (target.empty()) {
            target = cell.item.id;
        } else {
            const auto& other = m_folders[cell.item.id].apps;
            apps.insert(apps.end(), other.begin(), other.end());
        }
    }
    for (const auto& app : apps) RemoveFromHome(app);
    const bool is_new = target.empty();
    if (is_new) {
        int n = 1;
        while (m_folders.contains("f" + std::to_string(n))) n++;
        target = "f" + std::to_string(n);
        m_folders[target].name = "Klasör";
        auto& items = m_pages[page < 0 ? m_page : page];
        items.insert(page < 0 ? items.end() : items.begin() + std::min(at, items.size()), {Kind::Folder, target});
    }
    auto& folder = m_folders[target].apps;
    folder.insert(folder.end(), apps.begin(), apps.end());
    m_selected.clear();
    m_focus = "f:" + target;
    Rebuild();
    if (const auto cell = FindCell(m_focus)) m_page = cell->page;
    Save();
    Say(is_new ? "Klasör oluşturuldu" : "Klasöre eklendi");
}

void Launcher::RemoveSelected() {
    auto keys = m_selected;
    if (keys.empty()) keys.insert(m_focus);
    const bool all = m_drawer_mode.Get();
    size_t count = 0;
    for (const auto& key : keys) {
        const auto found = FindCell(key);
        if (!found) continue;
        const auto cell = *found;
        if (cell.item.kind == Kind::App && all) continue;
        if (cell.dock) {
            std::erase(m_dock, cell.item.id);
        } else {
            for (auto& page : m_pages) {
                std::erase_if(page, [&](const Item& i) { return i.kind == cell.item.kind && i.id == cell.item.id; });
            }
            // without a drawer, the apps of a folder go back to the page.
            if (cell.item.kind == Kind::Folder) m_folders.erase(cell.item.id);
        }
        count++;
    }
    m_selected.clear();
    if (!count) {
        Say("Çekmecesiz modda uygulama kaldırılamaz");
        return;
    }
    Rebuild();
    Save();
    Say(all ? "Kaldırıldı" : "Kaldırıldı, çekmecede duruyor");
}

void Launcher::SortHome() {
    std::vector<std::string> apps;
    for (const auto& page : m_pages) {
        for (const auto& item : page) if (item.kind == Kind::App) apps.emplace_back(item.id);
    }
    std::ranges::stable_sort(apps, [this](const auto& a, const auto& b) { return Fold(Name(a)) < Fold(Name(b)); });
    if (m_sort == 1) {
        std::ranges::stable_sort(apps, [this](const auto& a, const auto& b) { return Hue(Colours(a).first) < Hue(Colours(b).first); });
    } else if (m_sort == 2) {
        const auto time = [this](const std::string& id) { const auto e = Find(id); return e ? e->hbini.timestamp : 0; };
        std::ranges::stable_sort(apps, [&](const auto& a, const auto& b) { return time(a) > time(b); });
    }
    size_t i = 0;
    for (auto& page : m_pages) {
        for (auto& item : page) if (item.kind == Kind::App) item.id = apps[i++];
    }
    static constexpr const char* names[]{"A'dan Z'ye sıralandı", "Renge göre sıralandı", "Son kullanılana göre sıralandı"};
    Say(names[m_sort]);
    m_sort = (m_sort + 1) % 3;
    Rebuild();
    Save();
}

void Launcher::ToggleClock() {
    size_t removed = 0;
    for (auto& page : m_pages) removed += std::erase_if(page, [](const Item& i) { return i.kind == Kind::Clock; });
    if (!removed) {
        auto& page = m_pages[std::clamp<int>(m_page, 0, m_pages.size() - 1)];
        page.insert(page.begin(), {Kind::Clock, "clock"});
    }
    Rebuild();
    Save();
    Say(removed ? "Saat kaldırıldı" : "Saat eklendi");
}

void Launcher::ToggleDock() {
    const auto found = FindCell(m_focus);
    if (!found || found->item.kind != Kind::App) {
        Say("Dock'a yalnızca uygulama eklenir");
        return;
    }
    const auto cell = *found;
    if (cell.dock) {
        std::erase(m_dock, cell.item.id);
        m_pages[std::clamp<int>(m_page, 0, m_pages.size() - 1)].push_back(cell.item);
        m_focus = "a:" + cell.item.id;
    } else if (m_dock.size() >= DOCK_MAX) {
        Say("Dock dolu");
        return;
    } else {
        RemoveFromHome(cell.item.id);
        m_dock.emplace_back(cell.item.id);
        m_focus = "d:" + cell.item.id;
    }
    Rebuild();
    Save();
}

void Launcher::MoveFocused(int by) {
    const auto cell = FindCell(m_focus);
    if (!cell) return;
    if (cell->dock) {
        const int at = std::ranges::find(m_dock, cell->item.id) - m_dock.begin();
        if (at + by < 0 || at + by >= int(m_dock.size())) return;
        std::swap(m_dock[at], m_dock[at + by]);
    } else {
        auto& page = m_pages[cell->page];
        const int at = std::ranges::find(page, cell->item.id, &Item::id) - page.begin();
        if (at + by >= 0 && at + by < int(page.size())) {
            std::swap(page[at], page[at + by]);
        } else {
            // over the edge: the end of the previous page, or the start of the next.
            const int to = cell->page + by;
            if (to < 0 || page.size() < 2) return;
            const auto item = page[at];
            page.erase(page.begin() + at);
            if (to >= int(m_pages.size())) m_pages.emplace_back();
            auto& next = m_pages[to];
            next.insert(by > 0 ? next.begin() : next.end(), item);
            m_page = to;
        }
    }
    Rebuild();
    Save();
}

// ---------------------------------------------------------------- windows

auto Launcher::HomeIcon(const std::string& id, Rect& out) -> bool {
    for (const auto& cell : m_cells) {
        if (!cell.dock && cell.page != m_page) continue;
        if (cell.item.kind == Kind::App && cell.item.id == id) {
            out = cell.icon;
            return true;
        }
        if (cell.item.kind == Kind::Folder) {
            const auto& apps = m_folders[cell.item.id].apps;
            const auto icons = FolderIcons(cell);
            for (size_t i = 0; i < icons.size(); i++) {
                if (apps[i] == id) {
                    out = icons[i];
                    return true;
                }
            }
        }
    }
    return false;
}

void Launcher::OpenApp(const std::string& id, const Rect* from, bool preview) {
    if(id==FILES && !preview){ App::Push<filebrowser::Menu>(0); return; }
    if (!IsValid(id)) return;
    const int anim = std::clamp<int>(m_anim.Get(), Pixel, Miui11);
    const bool settings = id == SETTINGS;

    SetEdit(false);
    if (!m_folder.empty()) CloseFolder();
    if (m_drawer.to > 0) CloseDrawer();
    if (m_panel.to > 0) SetPanel(false);

    // the one before keeps closing behind it, or goes at once.
    if (!m_current.empty() && m_current != id) {
        const auto previous = std::exchange(m_current, {});
        if (anim != Ios && anim < Miui12) CloseWindow(previous);
        else std::erase_if(m_windows, [&](const auto& w) { return w.id == previous; });
    }

    auto it = std::ranges::find(m_windows, id, &Window::id);
    const bool resume = it != m_windows.end();
    Window w{};
    if (resume) {
        w = *it;
        m_windows.erase(it);
        w.splash0 = w.splash;
        w.alpha0 = w.alpha;
    } else {
        w.id = id;
        w.cur = from ? *from : Rect{W / 2 - 40, H / 2 - 40, 80, 80, 18};
        if (anim == Miui11) {
            w.cur = {W * .08f, H * .08f, W * .84f, H * .84f, 32};
            w.alpha = w.alpha0 = 0;
        }
    }
    w.fixed_splash = !settings;
    w.closing = w.dead = false;
    w.from = w.cur;
    w.to = {0, 0, W, H, 0};
    w.x = w.v = 0;
    w.running = true;
    w.stop_at = 2;
    w.fade_at = 0;
    w.fade_len = anim == Miui11 ? .55f : 0;
    if (anim != Miui11) w.alpha = w.alpha0 = 1;
    // stiffness, damping, and when the splash goes.
    static constexpr float table[6][4]{{280, 30, .08f, .24f}, {210, 21, .28f, .32f}, {265, 25, .12f, .26f}, {360, 34, .06f, .18f}, {300, 31, .18f, .28f}, {340, 36, 0, 0}};
    const auto& t = table[anim];
    w.k = t[0]; w.c = t[1]; w.splash_at = t[2]; w.splash_len = t[3];
    if (anim == Miui11 && settings) w.splash = w.splash0 = 0;
    w.done = {};
    if (!settings && !preview) {
        m_launching = true;
        m_launched = 0;
        w.stop_at = .995f;
        // a frame later, so that the last thing on the screen is the full window.
        w.done = [this, id] { m_events.push_back({m_now, [this, id] { Launch(id); }}); };
    }
    m_windows.emplace_back(std::move(w));
    m_current = id;
    m_ring_valid = false;
    m_away.To(1, m_now, .52f * Speed(), EASE);
    if (settings && !resume) {
        m_in_pane = false;
        m_row = 0;
        m_pane_scroll = m_pane_target = 0;
    }
}

void Launcher::CloseWindow(const std::string& id) {
    const auto it = std::ranges::find(m_windows, id, &Window::id);
    if (it == m_windows.end()) return;
    auto& w = *it;
    const int anim = std::clamp<int>(m_anim.Get(), Pixel, Miui11);
    Rect icon;
    const bool found = HomeIcon(id, icon);

    w.closing = w.running = true;
    w.from = w.cur;
    w.to = found ? icon : Rect{W / 2 - 40, H / 2 - 40, 80, 80, 18};
    w.x = w.v = 0;
    w.splash0 = w.splash;
    w.alpha0 = w.alpha;
    w.stop_at = 2;
    static constexpr float table[6][4]{{300, 29, .05f, .26f}, {260, 30, .05f, .3f}, {275, 27, .08f, .28f}, {350, 33, .05f, .22f}, {290, 27, .02f, .22f}, {380, 40, 2, 1}};
    w.k = table[anim][0]; w.c = table[anim][1]; w.splash_at = table[anim][2]; w.splash_len = table[anim][3];
    w.fade_at = w.fade_len = 0;
    if (anim == Miui11) {
        w.to = {W * .08f, H * .08f, W * .84f, H * .84f, 32};
        w.fade_len = .6f;
    } else if (!found) {
        w.fade_at = .38f;
        w.fade_len = .5f;
    } else if (anim == Miui12) {
        w.stop_at = .94f;
    }
    w.done = [this, id, bounce = found && anim != Ios && anim != Miui11] {
        if (bounce) {
            m_bounce = id;
            m_bounce_start = m_now;
        }
    };
}

void Launcher::CloseApp() {
    if (m_current.empty()) return;
    const auto id = std::exchange(m_current, {});
    m_ring_valid = false;
    m_away.To(0, m_now, .52f * Speed(), EASE);
    CloseWindow(id);
}

auto Launcher::Mix(const Rect& a, const Rect& b, float p, bool closing, int anim) -> Rect {
    const float cp = Clamp(p);
    const float w = std::max(1.f, Lerp(a.w, b.w, p)), h = std::max(1.f, Lerp(a.h, b.h, p));
    const auto via = [&](float middle, float at) {
        return cp < at ? Lerp(a.r, middle, cp / at) : Lerp(middle, b.r, (cp - at) / (1 - at));
    };
    float r;
    if (anim == OneUi) r = via(116, closing ? .24f : .68f);
    else if (anim == ColorOs) r = via(std::max({44.f, a.r, b.r}), closing ? .18f : .76f);
    else r = closing ? via(std::max(38.f, b.r), .16f) : via(std::max(38.f, a.r), .78f);
    return {Lerp(a.x, b.x, p), Lerp(a.y, b.y, p), w, h, std::clamp(r, 0.f, std::min(w, h) / 2)};
}

void Launcher::StepWindows(float dt) {
    const int anim = std::clamp<int>(m_anim.Get(), Pixel, Miui11);
    std::vector<std::function<void()>> done;
    for (auto& w : m_windows) {
        if (!w.running) continue;
        const float step = dt / Speed() / 6;
        for (int i = 0; i < 6; i++) {
            w.v += (-w.k * (w.x - 1) - w.c * w.v) * step;
            w.x += w.v * step;
        }
        float p = w.x;
        const bool end = (std::abs(p - 1) < .0015f && std::abs(w.v) < .02f) || p >= w.stop_at;
        if (end) p = 1;
        w.cur = end ? w.to : Mix(w.from, w.to, p, w.closing, anim);
        if (w.closing) {
            w.splash = std::max(w.splash0, Clamp((p - w.splash_at) / w.splash_len));
            if (w.fade_len > 0) w.alpha = std::min(w.alpha0, 1 - Clamp((p - w.fade_at) / w.fade_len));
        } else {
            if (w.splash_len > 0) w.splash = std::min(w.splash0, 1 - Clamp((p - w.splash_at) / w.splash_len));
            if (w.fade_len > 0) w.alpha = std::max(w.alpha0, Clamp(p / w.fade_len));
        }
        if (w.fixed_splash) w.splash = 1;
        if (end) {
            w.running = false;
            w.dead = w.closing;
            if (w.done) done.emplace_back(std::exchange(w.done, {}));
        }
    }
    std::erase_if(m_windows, [](const auto& w) { return w.dead; });
    for (const auto& run : done) run();
}

auto Launcher::Bounce(const std::string& id) -> float {
    if (m_bounce != id) return 1;
    const int anim = m_anim.Get();
    const float time = (anim == Miui12 ? .56f : anim == OneUi ? .38f : .3f) * Speed();
    const float t = float(m_now - m_bounce_start) / time;
    if (t >= 1) {
        m_bounce.clear();
        return 1;
    }
    const float p = Bezier(EASE, t);
    const auto keys = [&](float a, float b, float at, float c, float to) {
        return p < at ? Lerp(a, b, p / at) : p < to ? Lerp(b, c, (p - at) / (to - at)) : Lerp(c, 1, (p - to) / (1 - to));
    };
    return anim == Miui12 ? keys(.82f, 1.09f, .38f, .97f, .7f) : anim == OneUi ? keys(.86f, 1.07f, .45f, .98f, .75f) : keys(.9f, 1.04f, .5f, 1.f, .9f);
}

// ---------------------------------------------------------------- actions

void Launcher::Launch(const std::string& id) {
    const auto it = m_index.find(id);
    m_launched = m_now;
    if (it == m_index.end()) return;
    m_last_app.Set(id);
    m_menu.SetIndex(it->second);
    m_menu.LaunchEntry();
}

void Launcher::Activate(const std::string& id, const Rect& from) {
    App::PlaySoundEffect(SoundEffect::Focus);
    OpenApp(id, &from, false);
}

void Launcher::ShowOptions(const std::string& id) {
    const auto it = m_index.find(id);
    if (it == m_index.end()) {
        Say("Ayarlar için seçenek yok");
        return;
    }
    m_menu.SetIndex(it->second);
    m_menu.DisplayOptions();
}

void Launcher::OpenFolder(const Cell& cell) {
    m_folder = cell.item.id;
    m_folder_from = cell.icon;
    m_folder_focus = 0;
    m_folder_tween.Set(0);
    m_folder_tween.To(1, m_now, .46f * Speed(), EASE_FOLDER);
    m_ring_valid = false;
}

void Launcher::CloseFolder() {
    m_folder_tween.To(0, m_now, .34f * Speed(), EASE);
    m_ring_valid = false;
}

void Launcher::RenameFolder() {
    auto& folder = m_folders[m_folder];
    std::string out;
    if (R_SUCCEEDED(swkbd::ShowText(out, Tr("Klasör adı").c_str(), Tr("Klasör adı").c_str(), folder.name.c_str(), 1, 24)) && !out.empty()) {
        std::ranges::replace(out, '\n', ' ');
        folder.name = out;
        Save();
    }
}

// keeps an item that has grown on its page: when it does not fit at its place,
// it goes a little before that, rather than to the next page.
void Launcher::StayOn(const Item& item, int page, int place) {
    const auto key = (item.kind == Kind::Folder ? "f:" : "a:") + item.id;
    if (const auto now = FindCell(key); !now || now->page == page) return;
    for (int i = place; i >= 0; i--) {
        for (auto& p : m_pages) std::erase_if(p, [&](const Item& x) { return x.kind == item.kind && x.id == item.id; });
        if (page >= int(m_pages.size())) m_pages.resize(page + 1);
        auto& p = m_pages[page];
        p.insert(p.begin() + std::min<int>(i, p.size()), item);
        Reflow();
        if (const auto at = FindCell(key); at && at->page == page) break;
    }
}

void Launcher::ResizeFolder(const std::string& id, int w, int h) {
    const auto it = m_folders.find(id);
    if (it == m_folders.end() || (it->second.w == w && it->second.h == h)) return;
    const auto cell = FindCell("f:" + id);
    const Item item{Kind::Folder, id};
    const int page = cell ? cell->page : 0, place = cell ? PlaceOf(item, page) : 0;
    it->second.w = w;
    it->second.h = h;
    const int focus = m_folder_focus;
    Reflow();
    if (cell) StayOn(item, page, place);
    m_folder_focus = focus;
    if (const auto now = FindCell("f:" + id)) {
        if (m_page != now->page) m_page = now->page;
        if (m_folder == id) m_folder_from = now->icon;
    }
    Haptic(.25f);
    Save();
}

void Launcher::NextSize(const std::string& id) {
    const auto& folder = m_folders[id];
    int at = 0;
    for (int i = 0; i < int(std::size(FOLDER_SIZES)); i++) {
        if (FOLDER_SIZES[i][0] == folder.w && FOLDER_SIZES[i][1] == folder.h) at = i + 1;
    }
    const auto& size = FOLDER_SIZES[at % std::size(FOLDER_SIZES)];
    ResizeFolder(id, size[0], size[1]);
    if (m_folder.empty()) Say("Klasör boyutu " + std::to_string(size[0]) + " × " + std::to_string(size[1]));
}

void Launcher::OpenDrawer() {
    m_drawer_start = m_now;
    m_drawer_focus = 0;
    m_drawer_scroll = m_drawer_target = 0;
    m_drawer.To(1, m_now, .46f * Speed(), EASE_DRAWER);
    m_ring_valid = false;
}

void Launcher::CloseDrawer() {
    m_drawer.To(0, m_now, .46f * Speed(), EASE);
    m_ring_valid = false;
    if (!m_query.empty()) {
        m_query.clear();
        RebuildDrawer();
    }
}

void Launcher::Search() {
    std::string out;
    if (R_SUCCEEDED(swkbd::ShowText(out, Tr("Uygulama ara").c_str(), Tr("Uygulama ara").c_str(), m_query.c_str(), 0, 32))) {
        m_query = out;
        m_drawer_focus = 0;
        m_drawer_scroll = m_drawer_target = 0;
        m_drawer_start = Now();
        RebuildDrawer();
    }
}

void Launcher::SetPanel(bool open) {
    if (open && m_panel.to <= 0) {
        m_power = m_tile_edit = false;
        // on the first tile, past the buttons and the sliders.
        m_panel_focus = 6;
    }
    m_panel.To(open, m_now, (open ? .42f : .3f) * Speed(), EASE_OUT);
    m_ring_valid = false;
}

void Launcher::LockScreen() {
    // Suspend the active surface until unlock.
    m_locked = true;
    m_lock_cover = false;
    m_lock.Set(0);
    m_ring_valid = false;
}

void Launcher::PullLock() {
    if (!m_lock_cover) m_lock.Set(1);
    m_lock_cover = true;
    const float time = .36f * LockSpeed();
    m_lock.To(0, m_now, time, EASE_OUT);
    m_events.push_back({m_now + time, [this] { LockScreen(); }});
}

auto Launcher::CanBack() -> bool {
    return !m_locked && (m_current == SETTINGS || m_panel.to > 0 || !m_folder.empty() || m_drawer.to > 0 || m_edit);
}

void Launcher::Back() {
    if (m_panel.to > 0) {
        if (m_power || m_tile_edit) m_power = m_tile_edit = false, m_panel_focus = 0;
        else SetPanel(false);
    } else if (m_current == SETTINGS) {
        if(m_category==Apps&&m_game_id){GameDetails(0);return;}
        if(m_category==Apps&&!m_info_id.empty()){AppDetails("");return;}
        if(m_category==Style && m_detail){Detail(0);return;}
        if (m_in_pane && m_pad) m_in_pane = false;
        else CloseApp();
    } else if (!m_folder.empty()) {
        CloseFolder();
    } else if (m_drawer.to > 0) {
        if (m_query.empty()) CloseDrawer();
        else m_query.clear(), RebuildDrawer();
    } else {
        SetEdit(false);
    }
}

void Launcher::GoHome() {
    if (m_panel.to > 0) SetPanel(false);
    if (!m_folder.empty()) CloseFolder();
    if (m_drawer.to > 0) CloseDrawer();
    SetEdit(false);
    CloseApp();
}

void Launcher::Haptic(float strength) {
    if (m_haptic.Get()) m_device.Haptic(strength);
}

void Launcher::SetSwitch(option::OptionLong& option, bool on) {
    option.Set(on);
    Haptic();
}

void Launcher::OpenSettings(int category) {
    if (m_panel.to > 0) SetPanel(false);
    if (m_current != SETTINGS) {
        Rect from;
        OpenApp(SETTINGS, HomeIcon(SETTINGS, from) ? &from : nullptr, false);
    }
    if(m_detail) Detail(0);
    if(!m_info_id.empty())AppDetails("");
    m_game_id=0;
    m_category = category;
    ShowCategory();
    m_in_pane = false;
    m_pane_scroll = m_pane_target = 0;
}

void Launcher::Unlock() {
    m_locked = false;
    m_lock_cover = false;
    Haptic(.2f);
    m_lock.To(1, m_now, .52f * Speed(), EASE_LOCK);
    m_cascade = m_now;
    App::PlaySoundEffect(SoundEffect::Focus);
}

void Launcher::Preview() {
    CloseApp();
    for (const auto& cell : m_cells) {
        if (cell.item.kind != Kind::App || cell.item.id == SETTINGS || (!cell.dock && cell.page != m_page)) continue;
        const double at = m_now + .55 * Speed();
        m_events.push_back({at, [this, id = cell.item.id] {
            Rect from;
            OpenApp(id, HomeIcon(id, from) ? &from : nullptr, true);
        }});
        m_events.push_back({at + 1.2 * Speed(), [this] { CloseApp(); }});
        return;
    }
    Say("Ana ekranda önizlenecek uygulama yok");
}

void Launcher::PreviewLock() {
    CloseApp();
    m_events.push_back({m_now + .5 * Speed(), [this] { LockScreen(); }});
    m_events.push_back({m_now + .5 * Speed() + .75, [this] { Unlock(); }});
}

void Launcher::SetPage(int page) {
    m_page = std::clamp(page, 0, m_page_count - 1);
    const auto cell = FindCell(m_focus);
    if (cell && (cell->dock || cell->page == m_page)) return;
    for (const auto& c : m_cells) {
        if (!c.dock && c.page == m_page) {
            m_focus = c.key;
            return;
        }
    }
}

// ---------------------------------------------------------------- geometry

auto Launcher::IconRadius(float size) -> float {
    static constexpr float shapes[]{.28f, .5f, .14f, .4f, .48f, .36f};
    return size * shapes[std::clamp<long>(m_shape.Get(), 0, 5)];
}

auto Launcher::IconSize() -> float {
    return std::min(104.f, (W - PAGE_X * 2) / Columns() * .66f);
}

// the same for the home screen and the lock screen, so that it never jumps.
auto Launcher::WallRect() -> Rect {
    constexpr float s = 1.11f;
    return {(W - W * s) / 2 - std::clamp(m_scroll * 22, -30.f, 60.f), (H - H * s) / 2, W * s, H * s, 0};
}

// the icons inside of a folder: as large as they fit. when some are left over,
// the last place is for their number.
auto Launcher::FolderIcons(const Cell& cell) -> std::vector<Rect> {
    const auto& folder = m_folders[cell.item.id];
    const auto& b = cell.icon;
    const bool tiny = folder.w * folder.h == 1;
    const float pad = tiny ? b.w * .07f : 13, gap = tiny ? b.w * .04f : 11, least = tiny ? 0 : 62, most = IconSize() * .92f;
    const int count = folder.apps.size();
    if(tiny && count==2){
        const float w=std::round(b.w*.61f);
        return {{std::round(b.x+2),std::round(b.y+2),w,w,IconRadius(w)},
                {std::round(b.x+b.w-w-2),std::round(b.y+b.h-w-2),w,w,IconRadius(w)}};
    }
    int cols = 1, rows = 1;
    float size = 0;
    for (int pass = 0; pass < 2 && !size; pass++) {
        // the first pass looks for one that has room for all.
        for (int r = 1; r <= (tiny ? 2 : 4); r++) {
            for (int c = 1; c <= (tiny ? 2 : 9); c++) {
                const float s = std::min({(b.w - pad * 2 - gap * (c - 1)) / c, (b.h - pad * 2 - gap * (r - 1)) / r, most});
                if (s < least || (!pass && c * r < count)) continue;
                if (pass ? c * r > cols * rows || (c * r == cols * rows && s > size) : s > size + .5f) cols = c, rows = r, size = s;
            }
        }
        if (tiny && !size) pass = 0, cols = rows = 2, size = (b.w - pad * 2 - gap) / 2;
    }
    const int room = cols * rows, shown = count > room && !tiny ? room - 1 : std::min(count, room);
    const float step_x = cols > 1 ? std::min((b.w - pad * 2 - size) / (cols - 1), size * 1.5f) : 0, step_y = rows > 1 ? std::min((b.h - pad * 2 - size) / (rows - 1), size * 1.5f) : 0;
    const float x = b.x + (b.w - step_x * (cols - 1) - size) / 2, y = b.y + (b.h - step_y * (rows - 1) - size) / 2;
    std::vector<Rect> out;
    for (int i = 0; i < shown + (count > room && !tiny); i++) {
        out.push_back({x + (i % cols) * step_x, y + (i / cols) * step_y, size, size, IconRadius(size)});
    }
    return out;
}

auto Launcher::FolderPanel() -> Rect {
    const int count = m_folders[m_folder].apps.size(), rows = std::clamp((count + 5) / 6, 1, 3), cols = std::clamp(count, 4, 6);
    const float h = rows * OPEN_H + 32, w = cols * OPEN_W + 32;
    return {W / 2 - w / 2, 352 - h / 2, w, h, 44};
}

auto Launcher::FolderCell(int i) -> Rect {
    const auto p = FolderPanel();
    // the rows past the third are reached by the focus.
    const int skip = std::max(0, m_folder_focus / 6 - 2);
    return {p.x + 16 + (i % 6) * OPEN_W, p.y + 18 + (i / 6 - skip) * OPEN_H, OPEN_W, OPEN_H - 4, 24};
}

auto Launcher::FolderIcon(int i) -> Rect {
    const auto b = FolderCell(i);
    return {b.x + (b.w - 102) / 2, b.y + 4, 102, 102, IconRadius(102)};
}

// the sizes to choose from, under the folder that is open.
auto Launcher::SizeChips() -> std::vector<Rect> {
    constexpr int count = std::size(FOLDER_SIZES);
    constexpr float w = 112, gap = 8;
    const float x = W / 2 - (count * (w + gap) - gap) / 2, y = FolderPanel().y + FolderPanel().h + 14;
    std::vector<Rect> out;
    for (int i = 0; i < count; i++) out.push_back({x + i * (w + gap), y, w, 54, 18});
    return out;
}

// the corner of a folder that is pulled to change its size.
auto Launcher::SizeHandle(const Cell& cell) -> Rect {
    const auto& r = cell.icon;
    return {r.x + r.w - 26, r.y + r.h - 26, 40, 40, 20};
}

auto Launcher::DrawerCell(int i) -> Rect {
    const int cols = Columns();
    const float w = (W - PAGE_X * 2) / cols;
    return {PAGE_X + (i % cols) * w, DRAWER_Y + (i / cols) * ROW_H, w, ROW_H - 4, 24};
}

auto Launcher::DrawerIcon(int i) -> Rect {
    const auto c = DrawerCell(i);
    const float size = IconSize();
    return {c.x + (c.w - size) / 2, c.y + ICON_Y, size, size, IconRadius(size)};
}

auto Launcher::DrawerHeight() -> float {
    const int rows = (m_drawer_items.size() + Columns() - 1) / Columns();
    return std::max(0.f, DRAWER_Y + rows * ROW_H - DRAWER_END);
}

auto Launcher::CategoryBox(int i) -> Rect {
    return {28, LIST_Y + i * LIST_H - m_list_scroll, 428, LIST_H - 4, 32};
}

auto Launcher::ListHeight() -> float {
    return LIST_Y + CATEGORY_COUNT * LIST_H - 700;
}

// scrolls the list to the one that is open.
void Launcher::ShowCategory() {
    const float y = m_category * LIST_H, room = 700 - LIST_Y;
    m_list_target = std::clamp(std::clamp(m_list_target, y + LIST_H * 2 - room, std::max(y - LIST_H, y + LIST_H * 2 - room)), 0.f, ListHeight());
}

auto Launcher::EditTools() -> std::vector<Tile> {
    std::vector<Tile> out{
        {{}, glyph::FOLDER, "Grupla", gfx::getButton(Button::Y), false, [this] { Group(); }},
        {{}, glyph::TRASH, "Kaldır", gfx::getButton(Button::X), false, [this] { RemoveSelected(); }},
        {{}, glyph::RESIZE, "Boyut", gfx::getButton(Button::SELECT), false, [this] {
            const auto cell = FindCell(m_focus);
            if (cell && cell->item.kind == Kind::Folder) NextSize(std::string{cell->item.id});
            else Say("Boyutu değişecek klasörü seç");
        }},
        {{}, glyph::SORT, "Sırala", gfx::getButton(Button::R2), false, [this] { SortHome(); }},
        {{}, glyph::CLOCK, "Saat", gfx::getButton(Button::L2), false, [this] { ToggleClock(); }},
        {{}, glyph::DOCK, "Dock", gfx::getButton(Button::L3), false, [this] { ToggleDock(); }},
        {{}, glyph::DONE, "Bitti", gfx::getButton(Button::B), false, [this] { SetEdit(false); }},
    };
    for (size_t i = 0; i < out.size(); i++) {
        out[i].box = {W / 2 + (float(i) - 3.5f) * 178 + 4, 8, 170, 54, 27};
    }
    return out;
}

auto Launcher::PanelTiles() -> std::vector<Tile> {
    constexpr float width = 560, pad = 22, inner = width - pad * 2, top = 52;
    // under the side of the status bar that opens it.
    const float x = (m_swap.Get() ? 20 : W - width - 20) + pad;
    const auto toggle = [this](auto change) {
        return [this, change] {
            change();
            Haptic();
        };
    };
    std::vector<Tile> out;
    const auto header = [&](float at, const char* glyph, const char* title, bool on, std::function<void()> act) {
        out.push_back({{at, top + 14, 54, 54, 27}, glyph, title, "", on, std::move(act), TileType::Header});
    };
    header(x, glyph::EDIT, "Düzenle", m_tile_edit, [this] { m_tile_edit = !m_tile_edit; m_power = false; Haptic(); });
    header(x + 62, glyph::GEAR, "Ayarlar", false, [this] { OpenSettings(m_category); });
    header(x + inner - 54, glyph::POWER, "Güç", m_power, [this] { m_power = !m_power; m_tile_edit = false; Haptic(); });

    if (m_power) {
        const auto button = [&](int i, const char* glyph, const char* title, const char* info, std::function<void()> act) {
            out.push_back({{x, top + 84 + i * 96.f, inner, 86, 43}, glyph, title, info, false, std::move(act), TileType::Wide});
        };
        const auto failed = [this] { Say("Konsol buna izin vermedi"); };
        button(0, glyph::RESTART, "Yeniden başlat", "Konsol yeniden başlar", [failed] { if (!Device::Power(true)) failed(); });
        button(1, glyph::POWER, "Kapat", "Konsol tamamen kapanır", [failed] { if (!Device::Power(false)) failed(); });
        button(2, glyph::LEAVE, "Leylak'tan çık", "Konsolun ana menüsüne dön", [] { App::Exit(); });
        return out;
    }

    Tile slider{{x, top + 86, inner, 54, 17}, glyph::DISPLAY, "Parlaklık", "%" + std::to_string(std::lround(m_device.brightness * 100))};
    slider.type = TileType::Slider;
    slider.available = m_device.has_brightness;
    slider.value = m_device.brightness;
    slider.set = [this](float v) { m_device.SetBrightness(v); };
    out.push_back(slider);
    slider = {{x, top + 158, inner - 68, 54, 17}, m_device.mute || m_device.volume <= 0 ? glyph::MUTED : glyph::VOLUME, "Ses", "%" + std::to_string(std::lround(m_device.volume * 100))};
    slider.type = TileType::Slider;
    slider.available = m_device.has_volume;
    slider.value = m_device.mute ? 0 : m_device.volume;
    slider.set = [this](float v) { m_device.SetVolume(v); };
    slider.act = [this] { m_device.SetMute(!m_device.mute); Haptic(); };
    out.push_back(slider);
    out.push_back({{x + inner - 54, top + 158, 54, 54, 27}, nullptr, "Ses ayarları", "", true, [this] { OpenSettings(Sound); }, TileType::Header});

    const size_t first = out.size();
    const auto add = [&](char id, const char* glyph, const std::string& title, const std::string& info, bool on, std::function<void()> act, bool available = true) {
        out.push_back({{}, glyph, title, info, on, std::move(act), std::isupper(id) ? TileType::Wide : TileType::Small, available, id});
    };
    const bool wifi = m_data.type == NifmInternetConnectionType_WiFi;
    const auto state = [](bool on) { return on ? "Açık" : "Kapalı"; };
    const std::string order = m_tiles.Get();
    for (const char id : order) {
        switch (std::tolower(id)) {
            case 'w': add(id, glyph::WIFI, m_data.ip && !wifi ? "Ethernet" : "Wi-Fi", m_data.ip ? "Bağlı" : "Bağlı değil", m_data.ip != 0, [this] { OpenSettings(Net); }); break;
            case 'a': add(id, glyph::AIRPLANE, "Uçak modu", state(m_device.airplane), m_device.airplane, toggle([this] {
                if (!m_device.SetAirplane(!m_device.airplane)) Say("Uçak modu değiştirilemedi");
            }), m_device.has_airplane); break;
            case 'd': add(id, glyph::NIGHT, "Koyu tema", state(m_night.Get()), m_night.Get(), toggle([this] { m_night.Set(!m_night.Get()); })); break;
            case 'v': add(id, glyph::VIBRATION, "Titreşim", state(m_haptic.Get()), m_haptic.Get(), toggle([this] { m_haptic.Set(!m_haptic.Get()); })); break;
            case 'b': add(id, glyph::AUTO, "Otomatik parlaklık", state(m_device.auto_brightness), m_device.auto_brightness, toggle([this] { m_device.SetAutoBrightness(!m_device.auto_brightness); }), m_device.has_auto); break;
            case 'l': add(id, glyph::LOCK, "Kilitle", "", false, [this] { PullLock(); }); break;
            case 's': add(id, glyph::STORAGE, "microSD", m_data.sd_total > 1 ? SizeText(m_data.sd_free) : "Bilgi yok", false, [this] { OpenSettings(Storage); }); break;
            case 'p': add(id, glyph::BATTERY, "Pil", m_has_battery ? "%" + std::to_string(m_battery) : "Bilgi yok", m_charging, [this] { OpenSettings(Power); }); break;
            case 'e': add(id, glyph::HOME, "Ana ekranı düzenle", "", false, [this] { GoHome(); SetEdit(true); }); break;
            default: break;
        }
    }
    const auto playing = mediaplayer::GetNowPlaying();
    if (playing && !m_tile_edit) {
        out.push_back({{}, playing->is_paused ? glyph::PLAY : glyph::PAUSE, playing->title, playing->artist, !playing->is_paused, [] { mediaplayer::ToggleBackgroundPause(); }, TileType::Wide, true, '!'});
    }

    // each goes to the first place that is free.
    std::vector<std::array<bool, 4>> used;
    std::vector<std::pair<int, int>> places;
    for (size_t i = first; i < out.size(); i++) {
        const int size = out[i].id == '!' ? 4 : out[i].type == TileType::Wide ? 2 : 1;
        for (int at = 0;; at++) {
            const int row = at / 4, col = at % 4;
            if (row >= int(used.size())) used.emplace_back();
            if (col + size > 4) continue;
            bool is_free = true;
            for (int c = 0; c < size; c++) is_free &= !used[row][col + c];
            if (!is_free) continue;
            for (int c = 0; c < size; c++) used[row][col + c] = true;
            places.emplace_back(row, col);
            break;
        }
    }
    constexpr float gap = 10, column = (inner - gap * 3) / 4;
    const float height = std::min(88.f, 416.f / std::max<size_t>(1, used.size()) - gap);
    for (size_t i = 0; i < places.size(); i++) {
        auto& tile = out[first + i];
        const int size = tile.id == '!' ? 4 : tile.type == TileType::Wide ? 2 : 1;
        tile.box = {x + places[i].second * (column + gap), top + 230 + places[i].first * (height + gap), column * size + gap * (size - 1), height, height / 2};
    }
    return out;
}

auto Launcher::PanelBox(const std::vector<Tile>& tiles) -> Rect {
    float bottom = 0;
    for (const auto& tile : tiles) bottom = std::max(bottom, tile.box.y + tile.box.h);
    return {tiles.front().box.x - 22, 52, 560, bottom + 20 - 52, 40};
}

// changes the size of a tile, or moves it.
void Launcher::EditTile(char id, int move) {
    std::string order = m_tiles.Get();
    const auto at = order.find(id);
    if (at == std::string::npos) return;
    if (!move) {
        order[at] = std::isupper(id) ? std::tolower(id) : std::toupper(id);
    } else {
        const int to = int(at) + move;
        if (to < 0 || to >= int(order.size())) return;
        std::swap(order[at], order[to]);
        m_panel_focus += move;
    }
    m_tiles.Set(order);
    Haptic(.2f);
}

static std::string DiskAmount(s64 bytes){
    char buf[48];
    if(bytes>=1000000000)std::snprintf(buf,sizeof(buf),"%.2f GB",bytes/1e9);
    else std::snprintf(buf,sizeof(buf),"%.2f MB",bytes/1e6);
    std::string str=buf;if(leylak_lang::Turkish())std::replace(str.begin(),str.end(),'.',',');return str;
}
void Launcher::SwitchTab(bool games){
    m_games=games;m_game_id=0;m_info_id.clear();m_in_pane=true;
    m_row=m_part=0;m_pane_target=m_pane_scroll=0;m_ring_valid=false;
}
void Launcher::GameDetails(u64 id){
    if(id){m_saved_row=m_row;m_saved_scroll=m_pane_scroll;m_pane_scroll=m_pane_target=0;m_row=0;}
    else {m_row=m_saved_row;m_pane_scroll=m_pane_target=m_saved_scroll;}
    m_game_id=id;m_ring_valid=false;
}
void Launcher::ReadStats(u64 id){
    auto& stats=m_stats[id];
    auto nacp=std::make_unique<NacpStruct>();
    if(R_SUCCEEDED(title::GetControl(id,*nacp)))stats.version.assign(nacp->display_version,strnlen(nacp->display_version,sizeof(nacp->display_version)));
    title::MetaEntries entries;
    s64 bytes=0;bool ok=R_SUCCEEDED(title::GetMetaEntries(id,entries));u32 version=0;
    std::vector<NcmContentId> seen;
    for(const auto& m:entries){
        if(m.meta_type==NcmContentMetaType_Patch||m.meta_type==NcmContentMetaType_Application)
            version=std::max(version,m.version);
        if(m.storageID!=NcmStorageId_SdCard && m.storageID!=NcmStorageId_BuiltInUser)continue;
        auto& db=title::GetNcmDb(m.storageID);
        auto& cs=title::GetNcmCs(m.storageID);
        NcmContentMetaKey key{};key.id=m.application_id;key.version=m.version;key.type=m.meta_type;
        for(int offset=0;;){
            NcmContentInfo infos[32]{};s32 count=0;
            if(R_FAILED(ncmContentMetaDatabaseListContentInfo(&db,&count,infos,32,&key,offset))){ok=false;break;}
            for(int i=0;i<count;++i){
                const auto& cid=infos[i].content_id;
                if(std::ranges::any_of(seen,[&](const auto& k){return !std::memcmp(&k,&cid,sizeof(cid));}))continue;
                s64 size{};
                if(R_FAILED(ncmContentStorageGetSizeFromContentId(&cs,&size,&cid))){ok=false;continue;}
                bytes+=size;seen.push_back(cid);
            }
            if(count<32)break;
            offset+=count;
        }
    }
    if(stats.version.empty())stats.version=version?"v"+std::to_string(version):"Bilinmiyor";
    stats.space=ok && bytes>0?DiskAmount(bytes):"Boyut alınamadı";
}
void Launcher::RefreshTitles(){
    m_stats.clear();
    m_titles_read=true;m_titles.clear();
    if(!m_titles_init)m_titles_init=R_SUCCEEDED(title::Init());
    m_titles_error=!m_titles_init;
    if(m_titles_init){
        const auto rc=title::ForEachApplicationRecord([this](std::span<const NsApplicationRecord> records){
            for(auto& record:records){
                const u64 id=record.application_id;
                if((id&0x0500000000000000ULL)==0x0500000000000000ULL)continue;
                m_titles.push_back(id);
                title::PushAsync(id);
            }
        });
        m_titles_error=R_FAILED(rc);
    }
}
void Launcher::AppDetails(const std::string& id){
    if(!id.empty()){
        m_saved_scroll=m_pane_scroll;m_saved_row=m_row;
        m_row=0;m_pane_scroll=m_pane_target=0;
    }else{
        m_row=std::clamp(m_saved_row,0,std::max(0,int(m_sorted_apps.size())-1));
        m_pane_scroll=m_pane_target=m_saved_scroll;
    }
    m_info_id=id;m_part=0;m_ring_valid=false;
}
static const int languages[]={0,16,1,4,6,3,5,9,10,13,14,11,15,2,8,7,12,17};
static const char* nativeNames[]={"Sistem dili","Türkçe","English","Deutsch","Español","Français","Italiano","Nederlands","Português","Svenska","Tiếng Việt","Русский","Українська","日本語","한국어","简体中文","繁體中文","Magyar"};
static const char* localNames[]={"Konsolun dilini kullan","Türkçe","İngilizce","Almanca","İspanyolca","Fransızca","İtalyanca","Felemenkçe","Portekizce","İsveççe","Vietnamca","Rusça","Ukraynaca","Japonca","Korece","Basitleştirilmiş Çince","Geleneksel Çince","Macarca"};
void Launcher::WidgetGallery(){
    OpenSettings(Style);
    m_style_lock=false;
    Detail(7);
}
void Launcher::Detail(int n,bool apply) {
    if(m_detail==7&&!apply){
        m_widget_clock.Set(m_before[0]);m_widget_face.Set(m_before[1]);
        m_widget_tint.Set(m_before[2]);m_widget_width.Set(m_before[3]);
    }
    if(n==7){
        m_before[0]=m_widget_clock.Get();m_before[1]=m_widget_face.Get();
        m_before[2]=m_widget_tint.Get();m_before[3]=m_widget_width.Get();
        m_lock_tab=0;
    }
    if(m_detail==6 && !apply) {
        m_clock.Set(m_before[0]);m_face.Set(m_before[1]);m_face_colour.Set(m_before[2]);m_width.Set(m_before[3]);
    }
    if(n==6){
        m_before[0]=m_clock.Get();m_before[1]=m_face.Get();m_before[2]=m_face_colour.Get();m_before[3]=m_width.Get();
        m_lock_tab=0;
    }
    const bool finish=m_detail==7 && !n;
    m_detail=n;
    if(finish && apply){
        bool exists=false;
        for(const auto& page:m_pages)for(const auto& item:page)if(item.kind==Kind::Clock)exists=true;
        if(!exists)ToggleClock();
    }
    m_in_pane=true;m_row=m_part=0;
    if(n==4)m_part=m_shape.Get();
    m_pane_target=m_pane_scroll=0;m_ring_valid=false;
}
auto Launcher::Rows(int category) -> std::vector<Row> {
    const auto choice = [](const char* title, option::OptionLong& option, std::vector<const char*> labels) {
        Row row{RowType::Choice, title};
        row.option = &option;
        row.labels = std::move(labels);
        // what does not fit in one line gets more of them.
        if (row.labels.size() > 4) row.columns = row.labels.size() % 4 ? 3 : 4;
        return row;
    };
    const auto info = [](const char* title, const std::string& value) { return Row{RowType::Info, title, value}; };
    const auto button = [](const char* title, std::function<void()> act) {
        Row row{RowType::Button, title};
        row.act = std::move(act);
        return row;
    };
    const auto bar = [](const char* title, const std::string& value, float v) {
        Row row{RowType::Bar, title, value};
        row.bar = Clamp(v);
        return row;
    };
    const auto toggle = [](const char* title, const char* value, bool on, std::function<void()> act) {
        Row row{RowType::Switch, title, value};
        row.on = on;
        row.act = std::move(act);
        return row;
    };
    const auto slider = [](const char* title, float v, std::function<void(float)> set) {
        Row row{RowType::Slider, title, "%" + std::to_string(std::lround(v * 100))};
        row.bar = Clamp(v);
        row.set = std::move(set);
        return row;
    };
    const auto dark = [&] { return toggle("Koyu tema", "Renkler duvar kağıdına uyar", m_night.Get(), [this] { SetSwitch(m_night, !m_night.Get()); }); };
    const auto labels = [&] { return toggle("Uygulama adlarını göster", "", !m_labels.Get(), [this] { SetSwitch(m_labels, !m_labels.Get()); }); };
    std::vector<Row> out;
    char buf[64];

    switch (category) {
        case Net: {
            std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u", m_data.ip & 255, (m_data.ip >> 8) & 255, (m_data.ip >> 16) & 255, m_data.ip >> 24);
            const bool wifi = m_data.type == NifmInternetConnectionType_WiFi;
            out = {info("Bağlantı", !m_data.ip ? "Bağlı değil" : wifi ? "Wi-Fi" : "Ethernet"), info("IP adresi", m_data.ip ? buf : "-")};
            if (m_data.ip && wifi) out.emplace_back(bar("Sinyal gücü", std::to_string(m_data.strength) + " / 3", m_data.strength / 3.f));
            if (m_device.has_airplane) out.emplace_back(toggle("Uçak modu", "Kablosuz bağlantıyı kapatır", m_device.airplane, [this] {
                if (!m_device.SetAirplane(!m_device.airplane)) Say("Uçak modu değiştirilemedi");
                Haptic();
            }));
            return out;
        }
        case Apps: {
          if(m_games){
            if(m_game_id){
                if(!m_stats.contains(m_game_id))ReadStats(m_game_id);
                auto& stats=m_stats.at(m_game_id);
                auto* data=title::GetAsync(m_game_id);
                std::snprintf(buf,sizeof(buf),"%016llX",(unsigned long long)m_game_id);
                return {info("Kurulu içerik",stats.space),info("Sürüm",stats.version),
                    info("Yayıncı",data&&data->lang.author[0]?data->lang.author:"Bilinmiyor"),
                    info("Oyun kimliği",buf),button("Oyunlara dön",[this]{GameDetails(0);})};
            }
            if(!m_titles_read) RefreshTitles();
            if(m_titles.empty())out.push_back(info(m_titles_error?"Oyun listesi okunamadı":"Yüklü oyun bulunamadı",""));
            for(auto id:m_titles){
                std::snprintf(buf,sizeof(buf),"%016llX",(unsigned long long)id);
                auto row=button(buf,[this,id]{GameDetails(id);});
                out.push_back(std::move(row));
            }
            out.push_back(button("Listeyi yenile",[this]{
                m_pane_target=m_pane_scroll=0;m_row=m_part=0;RefreshTitles();
            }));
            return out;
        }
            if(auto* e=Find(m_info_id)){
                std::snprintf(buf,sizeof(buf),"%.2f MB  ·  microSD",double(e->size)/1000000.);
                if(!e->is_32bit) out.push_back(button("Kaldır",[this]{
                    auto it=m_index.find(m_info_id);
                    if(it!=m_index.end()){m_menu.SetIndex(it->second);m_menu.ConfirmUninstall();}
                }));
                out.push_back(info("Depolama alanı",DiskAmount(e->size)+"  ·  microSD"));
                out.push_back(info("Sürüm",e->GetDisplayVersion()));
                out.push_back(info("Geliştirici",e->GetAuthor()));
                out.push_back(info("Dosya konumu",m_info_id));
                out.push_back(button(IsOnHome(m_info_id)?"Ana ekrandan kaldır":"Ana ekrana ekle",[this]{ToggleHome(m_info_id);}));
                return out;
            }
            for(auto& id:m_sorted_apps) if(auto* e=Find(id)){
                auto row=button(e->GetName(),[this,id]{AppDetails(id);});
                std::snprintf(buf,sizeof(buf),"%.2f MB",double(e->size)/1000000.);
                row.value=DiskAmount(e->size);
                const std::string version=e->GetDisplayVersion();
                if(!version.empty())row.value+="   ·   "+version;
                out.push_back(std::move(row));
            }
            if(out.empty())out.push_back(info("Uygulama bulunamadı","microSD / switch"));
            out.push_back(button("Listeyi yenile",[]{SignalChange();}));
            return out;
        }
        case Power:
            if (!m_has_battery) return {info("Pil", "Bilgi alınamadı")};
            return {
                bar("Pil seviyesi", "%" + std::to_string(m_battery), m_battery / 100.f),
                info("Durum", m_charging ? "Şarj oluyor" : "Şarj olmuyor"),
            };
        case Storage:
            return {
                bar("microSD", SizeText(m_data.sd_free, m_data.sd_total), 1 - float(m_data.sd_free) / std::max<s64>(1, m_data.sd_total)),
                bar("Sistem belleği", SizeText(m_data.emmc_free, m_data.emmc_total), 1 - float(m_data.emmc_free) / std::max<s64>(1, m_data.emmc_total)),
            };
        case Screen:
            if (m_device.has_brightness) out.emplace_back(slider("Parlaklık", m_device.brightness, [this](float v) { m_device.SetBrightness(v); }));
            if (m_device.has_auto) out.emplace_back(toggle("Otomatik parlaklık", "Ortam ışığına göre", m_device.auto_brightness, [this] { m_device.SetAutoBrightness(!m_device.auto_brightness); Haptic(); }));
            out.emplace_back(dark());
            out.emplace_back(toggle("Konsolu uyanık tut", "Ekran kendiliğinden kapanmaz", App::GetKeepAwakeEnable(), [this] { App::SetKeepAwakeEnable(!App::GetKeepAwakeEnable()); Haptic(); }));
            for(auto& row:std::vector<Row>{
                choice("Uygulama açılış animasyonu", m_anim, {"Pixel", "iOS", "One UI 7", "ColorOS 15", "MIUI 12", "MIUI 11"}),
                choice("Kilit açılışında ikonlar", m_casc, {"Pixel", "iOS", "One UI 7", "ColorOS", "MIUI 12", "MIUI 11", "Dökülme", "Kapalı"}),
                choice("Kilit açılış hızı", m_lock_speed, {"Hızlı", "Normal", "Yavaş", "Çok yavaş"}),
                choice("Genel animasyon hızı", m_speed, {"Hızlı", "Normal", "Yavaş", "Çok yavaş"}),
                button("Açılış animasyonunu önizle", [this] { Preview(); }),
                button("Kilit animasyonunu önizle", [this] { PreviewLock(); }),
            }) out.emplace_back(std::move(row));
            return out;
        case Sound:
            if (m_device.has_volume) {
                out.emplace_back(slider("Ses düzeyi", m_device.volume, [this](float v) { m_device.SetVolume(v); }));
                out.emplace_back(toggle("Sessiz", "", m_device.mute, [this] { m_device.SetMute(!m_device.mute); Haptic(); }));
            }
            out.emplace_back(toggle("Dokunma hissi", "Hareketlerde ve düğmelerde titreşim", m_haptic.Get(), [this] { SetSwitch(m_haptic, !m_haptic.Get()); }));
            return out;
        case Style: {
            if(!m_detail){
                out.push_back(button("Duvar kağıtları",[this]{Detail(1);}));
                if(m_style_lock){
                    out.push_back(button("Saat arayüzleri",[this]{Detail(6);}));
                    out.push_back(toggle("Başlangıçta kilit ekranı","",!m_lock_start.Get(),[this]{SetSwitch(m_lock_start,!m_lock_start.Get());}));
                    out.push_back(button("Şimdi kilitle",[this]{PullLock();}));
                } else {
                    out.push_back(button("Renkler",[this]{Detail(2);}));
                    out.push_back(button("Renk kontrastı",[this]{Detail(3);}));
                    out.push_back(button("Simgeler",[this]{Detail(4);}));
                    out.push_back(button("Düzen",[this]{Detail(5);}));
                }
                return out;
            }
            if(m_detail>=6) return Rows(100);
            auto wall = choice("Duvar kağıdı", m_wall, {"Leylak", "Orman", "Okyanus", "Mercan"});
            wall.type = RowType::Wall;
            wall.columns = 4;
            for (size_t i = 0; i < m_walls.size(); i++) {
                wall.labels.emplace_back("");
                if (OwnWall() && m_walls[i] == std::string{m_wall_file.Get()}) wall.now = 4 + i;
            }
            wall.pick = [this](int i) { PickWall(i); };
            auto colour = choice("Sistem rengi", m_colour, {"Duvar kağıdı", "Leylak", "Orman", "Okyanus", "Mercan", "Güneş"});
            colour.type = RowType::Colour;
            colour.columns = 0;
            out.emplace_back(wall);
            out.emplace_back(button("SD karttan duvar kağıdı ekle", [this] {
                App::Push<filebrowser::picker::Menu>([this](const fs::FsPath& path) {
                    AddWall(path);
                    return true;
                }, std::vector<std::string>{"jpg", "jpeg", "png", "bmp"});
            }));
            if (OwnWall()) out.emplace_back(button("Seçili duvar kağıdını sil", [this] { RemoveWall(); }));
            if(m_detail==1) return out;
            if(m_detail==2) return {colour};
            if(m_detail==3) return {choice("Renk kontrastı",m_contrast,{"Varsayılan","Orta","Yüksek"})};
            if(m_detail==5) return {choice("Düzen",m_cols,{"6 sütun","7 sütun","8 sütun"})};
            auto shape=choice("Simge şekli",m_shape,{"Yumuşak kare","Daire","Kare","Dört yaprak","Kurabiye","Kemer"});
            shape.columns=3;
            return {shape,labels()};
        }
        case Home:
            return {
                button("Saat widget’ı",[this]{WidgetGallery();}),
                toggle("Uygulama çekmecesi", "Kapalıyken hepsi ana ekranda durur", !m_drawer_mode.Get(), [this] { SetSwitch(m_drawer_mode, !m_drawer_mode.Get()); Rebuild(); }),
                labels(),

                button("Ana ekranı düzenle", [this] { CloseApp(); SetEdit(true); }),
                button("Ana ekran düzenini sıfırla", [this] {
                    static constexpr auto ask = "Sıfırlamak için bir kez daha bas";
                    if (m_message != ask || m_now > m_island_end) {
                        Say(ask);
                        return;
                    }
                    SetDefaultLayout();
                    m_page = 0;
                    Rebuild();
                    Save();
                    Say("Düzen sıfırlandı");
                }),
            };
        case Language: {
            for(int i=0;i<int(std::size(languages));i++){
                auto row=button(nativeNames[i],[this,i]{App::SetLanguage(languages[i]);RebuildDrawer();});
                row.value=i==1&&!leylak_lang::Turkish()?"Turkish":localNames[i];out.push_back(std::move(row));
            }
            return out;
        }
        case 100: {
            auto tab=choice("Stil",m_clock,{"Saat arayüzleri","Rakamlar","Renk"});
            tab.now=m_lock_tab;
            tab.pick=[this](int i){m_lock_tab=i;m_part=i;m_row=0;m_pane_target=m_pane_scroll=0;};
            out.push_back(tab);
            if(m_lock_tab==2){
                out.push_back(choice("Saat rengi",m_detail==7?m_widget_tint:m_face_colour,{"Vurgu rengi","İkinci renk","Düz"}));
                return out;
            }
            auto& widthOpt=m_detail==7?m_widget_width:m_width;
            auto width=slider("Kadran genişliği",widthOpt.Get()*.5f,[this](float v){
                auto& opt=m_detail==7?m_widget_width:m_width;
                const auto n=std::lround(2*Clamp(v));if(n!=opt.Get())opt.Set(n);
            });
            width.value=widthOpt.Get()==0?"Dar":widthOpt.Get()==1?"Normal":"Geniş";
            out.push_back(width);
            if (m_lock_tab) {
                auto face = choice("Saat yüzü (Leylak saatleri için)", m_detail==7?m_widget_face:m_face, {"Leylak"});
                for (const auto& each : clocks::FACES) face.labels.emplace_back(each.name);
                face.type = RowType::Face;
                face.columns = 4;
                out.push_back(std::move(face));
            } else {
                auto clock = choice("Saatler", m_detail==7?m_widget_clock:m_clock, {"Üst üste", "Tek satır", "Köşe", "Köşe tek", "Balon", "Analog", "Rakamlı", "Yazıyla", "Kod"});
                LoadMist();
                for (const auto& each : m_mist) clock.labels.emplace_back(each.name.c_str());
                if(m_detail==7){
                    const int classic=clock.labels.size();
                    clock.labels.insert(clock.labels.begin(),"Klasik");
                    const auto value=m_widget_clock.Get();
                    clock.now=value<0||value>=classic?0:int(value)+1;
                    clock.pick=[this](int i){m_widget_clock.Set(i-1);};
                }
                clock.type = RowType::Clock;
                clock.columns = 4;
                out.push_back(std::move(clock));
            }
            return out;
        }
        case Gestures:
            return {
                choice("Durum çubuğunu aşağı çekince", m_swap, {"Sol: kilit · Sağ: panel", "Sol: panel · Sağ: kilit"}),
                toggle("Kenardan geri hareketi", "Soldan ya da sağdan içeri kaydır", m_back.Get(), [this] { SetSwitch(m_back, !m_back.Get()); }),
                info("Alttan yukarı kaydır", "Ana ekran"),
                info("Ana ekranda yukarı kaydır", "Uygulamalar"),
                info("Uygulamaya uzun bas, ya da A'yı basılı tut", "Taşıma"),
                info("Boş yere uzun bas", "Düzenleme"),
            };
        default: {
            const bool ready = m_update == UpdateState::Available;
            auto update = button(ready ? "Güncelle" : "Güncellemeleri denetle", [this, ready] { ready ? InstallUpdate() : CheckUpdate(true); });
            update.value = ready ? "Leylak " + m_update_version : m_update == UpdateState::Checking ? "Denetleniyor…" : m_update == UpdateState::Latest ? "Güncel" : m_update == UpdateState::Failed ? "Denetlenemedi" : "";
            const auto v = hosversionGet();
            std::snprintf(buf, sizeof(buf), "%u.%u.%u", HOSVER_MAJOR(v), HOSVER_MINOR(v), HOSVER_MICRO(v));
            return {
                info("Başlatıcı", "Leylak " LEYLAK_VERSION),
                update,
                toggle("Açılışta denetle", "Yalnızca haber verir, kendiliğinden güncellemez", m_update_auto.Get(), [this] { SetSwitch(m_update_auto, !m_update_auto.Get()); }),
                info("Geliştiren", "@miyqwx"),
                info("Altyapı", "Sphaira"),
                info("Saat tasarımları", "Project Mist"),
                info("Arayüz", "Leylak Launcher"),
                info("Sistem sürümü", buf),
                info("Çalışma modu", App::IsApplication() ? "Uygulama" : "Applet (bellek kısıtlı)"),
            };
        }
    }
}

auto Launcher::LayoutRows(const std::vector<Row>& rows) -> std::vector<RowBox> {
    std::vector<RowBox> out;
    const float x = 500, w = 728;
    float y = PaneTop() + 16 - m_pane_scroll;
    // rows that follow each other are one group, with round ends.
    const auto plain = [&](size_t i) { return i < rows.size() && !rows[i].option; };
    for (size_t i = 0; i < rows.size(); i++) {
        const auto& row = rows[i];
        const int count = row.labels.size();
        RowBox box;
        if (row.option) {
            const int columns = row.columns ? row.columns : count, lines = (count + columns - 1) / columns;
            const float height = row.type == RowType::Wall ? 100 : row.type == RowType::Face ? 84 : row.type == RowType::Clock ? 148 : row.type == RowType::Colour ? 98 : m_category==Style&&m_detail==4 ? 132 : 60;
            const float gap = row.type == RowType::Wall || row.type == RowType::Clock ? 12 : row.type == RowType::Face ? 8 : 5, part = (w - gap * (columns - 1)) / columns;
            const float all = lines * (height + gap) - gap, round = row.type == RowType::Choice ? 18 : 24;
            box.box = {x, y + 38, w, all, row.type == RowType::Choice ? 28.f : 24.f};
            for (int j = 0; j < count; j++) box.parts.push_back({x + (part + gap) * (j % columns), y + 38 + (height + gap) * (j / columns), part, height, round});
            y += 38 + all + 20;
        } else {
            const float height = m_category==Style&&!m_detail ? 66 : row.type == RowType::Bar || row.type == RowType::Slider ? 108 : 78;
            box.box = {x, y, w, height, 6};
            y += height + (plain(i + 1) ? 3 : 14);
        }
        out.emplace_back(std::move(box));
    }
    return out;
}

// the clock stays in view over the rows that change it.
auto Launcher::PaneTop() -> float {
    if(m_category==Apps)return m_game_id||!m_info_id.empty()?263:180;
    return m_category==Style && !m_detail ? 312 : 126;
}

auto Launcher::Part(const Row& row) -> int {
    return std::clamp<int>(m_part, 0, std::max<int>(1, row.labels.size()) - 1);
}

auto Launcher::PaneHeight() -> float {
    const auto rows = Rows(m_category);
    const auto boxes = LayoutRows(rows);
    return std::max(0.f, boxes.back().box.y + boxes.back().box.h + m_pane_scroll - 676);
}

auto Launcher::Navigate(const std::vector<Rect>& rects, int current, int dx, int dy) -> int {
    if (current < 0 || current >= int(rects.size())) return rects.empty() ? -1 : 0;
    const auto& a = rects[current];
    const float ax = a.x + a.w / 2, ay = a.y + a.h / 2;
    int best = -1;
    float best_score = 1e9f;
    for (int i = 0; i < int(rects.size()); i++) {
        if (i == current) continue;
        const auto& b = rects[i];
        const float bx = b.x + b.w / 2 - ax, by = b.y + b.h / 2 - ay;
        // from edge to edge, so that a widget is as near as the icons next to it.
        const float along = dx ? (dx > 0 ? b.x - a.x - a.w : a.x - b.x - b.w) : (dy > 0 ? b.y - a.y - a.h : a.y - b.y - b.h);
        // how far it is to the side, past where the two overlap.
        const float side = dx ? std::max(0.f, std::abs(by) - (a.h + b.h) / 2 + 12) : std::max(0.f, std::abs(bx) - (a.w + b.w) / 2 + 12);
        if (along < -2 || (dx && side > 0)) continue;
        const float score = along + side * 3 + (dx ? std::abs(by) : std::abs(bx)) * .1f;
        if (score < best_score) {
            best_score = score;
            best = i;
        }
    }
    return best;
}

// ---------------------------------------------------------------- input

void Launcher::Update(Controller* controller, TouchInfo* touch) {
    m_now = Now();
    m_device.Tick();

    if (controller->m_kdown) m_pad = true;
    if (touch->is_touching || touch->is_clicked) m_pad = false;

    // what is not used here is for the menu: L, R, Y, plus and minus. the touch
    // is not, as its button hints are not drawn.
    Controller rest = *controller;
    const auto clear = [&rest](auto... buttons) {
        const u64 mask = ~(static_cast<u64>(buttons) | ...);
        rest.m_kdown &= mask;
        rest.m_kheld &= mask;
        rest.m_kup &= mask;
    };
    clear(Button::A, Button::B, Button::X, Button::L2, Button::R2, Button::L3, Button::R3, Button::ANY_DIRECTION);

    if (m_launching) {
        // still here: it did not start, or a question was answered with no.
        if (m_launched > 0 && m_now - m_launched > 1.2) {
            m_launching = false;
            m_last_app.Set("");
            CloseApp();
        }
        return;
    }
    if (!m_events.empty()) return;

    const auto is_root = [this] {
        return !m_locked && m_current.empty() && m_folder.empty() && m_drawer.to <= 0 && m_panel.to <= 0 && !m_edit && !m_carry.active;
    };
    const bool root = is_root();

    // once, when the home screen is there.
    if (root && !m_update_started) {
        m_update_started = true;
        if (m_update_auto.Get()) CheckUpdate(false);
    }
    if (root && m_update_tell && m_island.to <= 0) {
        m_update_tell = false;
        m_update_told.Set(m_update_version);
        Say("Yeni sürüm: Leylak " + m_update_version);
        m_island_end = m_now + 4;
    }

    UpdateTouch(touch);
    if (m_launching || !m_events.empty()) return;

    m_hold_seen = false;
    if (m_carry.active) {
        if (m_carry.pad) UpdateCarry(*controller);
    } else if (m_locked) {
        if (controller->GotDown(Button::A) || controller->GotDown(Button::B) || controller->GotDown(Button::UP)) Unlock();
    } else if (m_panel.to > 0) {
        UpdatePanel(*controller);
    } else if (m_current == SETTINGS) {
        UpdateSettings(*controller);
    } else if (!m_folder.empty() && m_folder_tween.to > 0) {
        UpdateFolder(*controller);
    } else if (m_drawer.to > 0) {
        UpdateDrawer(*controller);
    } else {
        UpdateHome(*controller);
    }

    if (!m_hold_seen) m_hold = -1;

    if (root && controller->GotDown(Button::B) && m_menu.HasAction(Button::B)) {
        m_menu.FireAction(Button::B);
        return;
    }
    if (!root || !is_root()) {
        clear(Button::L, Button::R, Button::Y, Button::SELECT);
    }
    TouchInfo none{};
    m_menu.MenuBase::Update(&rest, &none);
}

void Launcher::UpdateHome(Controller& c) {
    std::vector<Rect> rects;
    std::vector<const Cell*> cells;
    int current = -1;
    for (const auto& cell : m_cells) {
        if (!cell.dock && cell.page != m_page) continue;
        if (cell.key == m_focus) current = cells.size();
        cells.emplace_back(&cell);
        rects.emplace_back(cell.box);
    }

    const auto go = [&](int dx, int dy) {
        const int next = Navigate(rects, current, dx, dy);
        if (next >= 0) {
            m_focus = cells[next]->key;
            App::PlaySoundEffect(SoundEffect::Focus);
        }
        return next >= 0;
    };
    // the first item from that side of the page before or after.
    const auto turn = [&](int by) {
        const int page = m_page + by;
        if (page < 0 || page >= m_page_count) return;
        const float y = current >= 0 ? rects[current].y : 0;
        m_page = page;
        float best = 1e9f;
        for (const auto& cell : m_cells) {
            if (cell.dock || cell.page != page) continue;
            const float score = std::abs(cell.box.y - y) * 10 + (by > 0 ? cell.box.x : W - cell.box.x);
            if (score < best) {
                best = score;
                m_focus = cell.key;
            }
        }
        m_ring_valid = false;
        App::PlaySoundEffect(SoundEffect::Focus);
    };

    const auto cell = current >= 0 ? cells[current] : nullptr;
    const int a = HoldA(c);
    if (a == 2 && cell) {
        m_carry = {};
        m_carry.item = cell->item;
        m_carry.key = cell->key;
        m_carry.lifted = true;
        Haptic(.6f);
        StartCarry(true);
    } else if (c.GotDown(Button::RIGHT)) {
        if (!go(1, 0) && !(cell && cell->dock)) turn(1);
    } else if (c.GotDown(Button::LEFT)) {
        if (!go(-1, 0) && !(cell && cell->dock)) turn(-1);
    } else if (c.GotDown(Button::DOWN)) {
        if (!go(0, 1) && !m_edit) OpenDrawer();
    } else if (c.GotDown(Button::UP)) {
        if (!go(0, -1) && !m_edit) SetPanel(true);
    } else if (m_edit) {
        if (a == 1 && cell) ToggleSelected(*cell);
        else if (c.GotDown(Button::B) || c.GotDown(Button::R3)) SetEdit(false);
        else if (c.GotDown(Button::X)) RemoveSelected();
        else if (c.GotDown(Button::Y)) Group();
        else if (c.GotDown(Button::SELECT)) EditTools()[2].act();
        else if (c.GotDown(Button::R2)) SortHome();
        else if (c.GotDown(Button::L2)) ToggleClock();
        else if (c.GotDown(Button::L3)) ToggleDock();
        else if (c.GotDown(Button::L)) MoveFocused(-1);
        else if (c.GotDown(Button::R)) MoveFocused(1);
    } else if (a == 1 && cell) {
        // a copy: opening it may build the cells again.
        const auto chosen = *cell;
        if (chosen.item.kind == Kind::App) Activate(chosen.item.id, chosen.icon);
        else if (chosen.item.kind == Kind::Folder) OpenFolder(chosen);
        else WidgetGallery();
    } else if (c.GotDown(Button::X) && cell) {
        const auto chosen = *cell;
        if (chosen.item.kind == Kind::App) ShowOptions(chosen.item.id);
        else if (chosen.item.kind == Kind::Folder) NextSize(chosen.item.id);
    } else if (c.GotDown(Button::R2)) {
        OpenDrawer();
    } else if (c.GotDown(Button::L3)) {
        PullLock();
    } else if (c.GotDown(Button::R3)) {
        SetEdit(true);
    }
}

void Launcher::UpdateDrawer(Controller& c) {
    const int count = m_drawer_items.size(), cols = Columns();
    const int before = m_drawer_focus;
    if (c.GotDown(Button::B) && !m_query.empty()) {
        m_query.clear();
        RebuildDrawer();
        return;
    }
    if (c.GotDown(Button::B) || c.GotDown(Button::R2)) {
        CloseDrawer();
        return;
    }
    if (c.GotDown(Button::Y)) {
        Search();
        return;
    }
    if (c.GotDown(Button::UP) && m_drawer_focus < cols) {
        CloseDrawer();
        return;
    }
    if (!count) return;

    const std::string id = m_drawer_items[m_drawer_focus];
    const int a = HoldA(c);
    if (a == 2) {
        m_carry = {};
        m_carry.item = {Kind::App, id};
        m_carry.lifted = true;
        Haptic(.6f);
        StartCarry(true);
        return;
    }
    if (c.GotDown(Button::RIGHT)) m_drawer_focus = std::min(count - 1, m_drawer_focus + 1);
    else if (c.GotDown(Button::LEFT)) m_drawer_focus = std::max(0, m_drawer_focus - 1);
    else if (c.GotDown(Button::UP)) m_drawer_focus -= cols;
    else if (c.GotDown(Button::DOWN)) {
        if (m_drawer_focus / cols < (count - 1) / cols) m_drawer_focus = std::min(count - 1, m_drawer_focus + cols);
    } else if (a == 1) {
        auto from = DrawerIcon(m_drawer_focus);
        from.y -= m_drawer_scroll;
        Activate(id, from);
        return;
    } else if (c.GotDown(Button::X)) {
        ShowOptions(id);
        return;
    } else if (c.GotDown(Button::R3)) {
        ToggleHome(id);
        return;
    }
    if (before != m_drawer_focus) {
        App::PlaySoundEffect(SoundEffect::Focus);
        const float y = m_drawer_focus / cols * ROW_H;
        m_drawer_target = std::clamp(m_drawer_target, y - 370, y);
        m_drawer_target = std::clamp(m_drawer_target, 0.f, DrawerHeight());
    }
}

void Launcher::UpdateFolder(Controller& c) {
    const auto apps = m_folders[m_folder].apps;
    const int count = apps.size(), before = m_folder_focus;
    if (c.GotDown(Button::B) || !count) {
        CloseFolder();
        return;
    }
    if (c.GotDown(Button::Y)) {
        RenameFolder();
        return;
    }
    if (c.GotDown(Button::L) || c.GotDown(Button::R)) {
        // the size before, or the next.
        const auto& folder = m_folders[m_folder];
        for (int i = 0, n = std::size(FOLDER_SIZES); i < n; i++) {
            if (FOLDER_SIZES[i][0] != folder.w || FOLDER_SIZES[i][1] != folder.h) continue;
            const auto& to = FOLDER_SIZES[(i + (c.GotDown(Button::R) ? 1 : n - 1)) % n];
            ResizeFolder(m_folder, to[0], to[1]);
            return;
        }
        ResizeFolder(m_folder, 2, 2);
        return;
    }
    const auto id = apps[std::clamp(m_folder_focus, 0, count - 1)];
    const int a = HoldA(c);
    if (a == 2) {
        m_carry = {};
        m_carry.item = {Kind::App, id};
        m_carry.lifted = true;
        Haptic(.6f);
        StartCarry(true);
        return;
    }
    if (c.GotDown(Button::RIGHT)) m_folder_focus = std::min(count - 1, m_folder_focus + 1);
    else if (c.GotDown(Button::LEFT)) m_folder_focus = std::max(0, m_folder_focus - 1);
    else if (c.GotDown(Button::DOWN)) {
        if (m_folder_focus / 6 < (count - 1) / 6) m_folder_focus = std::min(count - 1, m_folder_focus + 6);
    } else if (c.GotDown(Button::UP)) {
        if (m_folder_focus >= 6) m_folder_focus -= 6;
    } else if (a == 1) {
        Activate(id, FolderIcon(m_folder_focus));
        return;
    } else if (c.GotDown(Button::X)) {
        ShowOptions(id);
        return;
    } else if (c.GotDown(Button::R3)) {
        // out of the folder, onto the page.
        RemoveFromHome(id);
        m_pages[std::clamp<int>(m_page, 0, m_pages.size() - 1)].push_back({Kind::App, id});
        Rebuild();
        Save();
        Say("Klasörden çıkarıldı");
        return;
    }
    if (before != m_folder_focus) App::PlaySoundEffect(SoundEffect::Focus);
}

void Launcher::UpdatePanel(Controller& c) {
    const auto tiles = PanelTiles();
    std::vector<Rect> rects;
    for (const auto& tile : tiles) rects.emplace_back(tile.box);
    m_panel_focus = std::clamp<int>(m_panel_focus, 0, tiles.size() - 1);
    const auto& tile = tiles[m_panel_focus];
    const int dx = c.GotDown(Button::RIGHT) - c.GotDown(Button::LEFT), dy = dx ? 0 : c.GotDown(Button::DOWN) - c.GotDown(Button::UP);
    const bool edits = m_tile_edit && tile.id;
    if (c.GotDown(Button::B)) {
        Back();
    } else if (c.GotDown(Button::A)) {
        App::PlaySoundEffect(SoundEffect::Focus);
        if (edits) EditTile(tile.id, 0);
        else if (tile.act && tile.available) tile.act();
    } else if (edits && (c.GotDown(Button::L) || c.GotDown(Button::R))) {
        EditTile(tile.id, c.GotDown(Button::R) ? 1 : -1);
    } else if (dx && tile.type == TileType::Slider) {
        if (tile.available) tile.set(Clamp(tile.value + dx / 15.f));
        if (m_panel_focus == 3) m_device.SaveBrightness();
    } else if (dx || dy) {
        const int next = Navigate(rects, m_panel_focus, dx, dy);
        if (next >= 0) {
            m_panel_focus = next;
            App::PlaySoundEffect(SoundEffect::Focus);
        } else if (dy > 0) {
            SetPanel(false);
        }
    }
}

void Launcher::UpdateSettings(Controller& c) {
    if(m_category==Apps){
        if(m_game_id&&c.GotDown(Button::LEFT)){GameDetails(0);return;}
        if(!m_game_id&&m_info_id.empty()&&(c.GotDown(Button::X)||c.GotDown(Button::L2)||c.GotDown(Button::R2))){
            SwitchTab(!m_games);return;
        }
    }
    if(m_category==Style){
        if(m_detail && c.GotDown(Button::X)){Detail(0,true);return;}
        if(!m_detail && (c.GotDown(Button::X)||c.GotDown(Button::L2)||c.GotDown(Button::R2))){
            m_style_lock=!m_style_lock;Detail(0);return;
        }
    }
    const auto rows = Rows(m_category);
    const int count = rows.size();
    const auto usable = [&](int i) { return rows[i].option || rows[i].act || rows[i].set; };
    const int by = c.GotDown(Button::DOWN) - c.GotDown(Button::UP);
    const int side = c.GotDown(Button::RIGHT) - c.GotDown(Button::LEFT);
    const auto show = [&] {
        const auto boxes = LayoutRows(rows);
        // of a row with many lines, the one that has the ring.
        const auto& b = rows[m_row].columns ? boxes[m_row].parts[Part(rows[m_row])] : boxes[m_row].box;
        const float y = b.y + m_pane_scroll, high = y - PaneTop() - 60, low = y + b.h - 668;
        m_pane_target = std::clamp(std::clamp(m_pane_target, std::min(low, high), high), 0.f, PaneHeight());
        m_ring_valid = m_ring_valid && m_pane_target == m_pane_scroll;
        App::PlaySoundEffect(SoundEffect::Focus);
    };

    if (c.GotDown(Button::B)) {
        Back();
        return;
    }
    if(m_category==Apps && !m_info_id.empty() && side<0){AppDetails("");return;}
    if (!m_in_pane) {

        if (by) {
            m_category = (m_category + by + CATEGORY_COUNT) % CATEGORY_COUNT;
            ShowCategory();
            m_pane_scroll = m_pane_target = 0;
            App::PlaySoundEffect(SoundEffect::Focus);
        } else if (c.GotDown(Button::A) || side > 0) {
            for (int i = 0; i < count && !m_in_pane; i++) {
                if (!usable(i)) continue;
                m_in_pane = true;
                m_row = i;
                m_part = rows[i].option ? rows[i].Value() : 0;
                m_ring_valid = false;
                show();
            }
        }
        return;
    }

    m_row = std::clamp(m_row, 0, count - 1);
    const auto& row = rows[m_row];
    const int part = Part(row), last = int(row.labels.size()) - 1;
    if (const int jump = c.GotDown(Button::R2) - c.GotDown(Button::L2); jump && row.columns) {
        // three lines at once.
        const int line = std::clamp(part / row.columns + jump * 3, 0, last / row.columns);
        m_part = std::min(line * row.columns + part % row.columns, last);
        show();
        return;
    }
    if (row.columns && by && part / row.columns + by >= 0 && part / row.columns + by <= last / row.columns) {
        m_part = std::min(part + by * row.columns, last);
        show();
    } else if (by) {
        for (int i = m_row + by; i >= 0 && i < count; i += by) {
            if (!usable(i)) continue;
            m_row = i;
            m_part = rows[i].option ? rows[i].Value() : 0;
            show();
            break;
        }
    } else if (row.columns) {
        // many to choose from: the ring moves, and A takes the one it is on.
        if (c.GotDown(Button::A)) {
            row.Pick(part);
            Rebuild();
            Haptic(.2f);
            App::PlaySoundEffect(SoundEffect::Focus);
        } else if (side < 0 && part % row.columns == 0) {
            if(m_detail) Detail(0); else m_in_pane=false;
        } else if (side && part + side <= last) {
            m_part = part + side;
            show();
        }
    } else if (row.option) {
        const long size = row.labels.size(), value = row.Value();
        const long next = c.GotDown(Button::A) ? (value + 1) % size : std::clamp(value + side, 0l, size - 1);
        if(side<0 && !value){if(m_detail) Detail(0);else m_in_pane=false;return;}
        if (next != value) {
            row.Pick(next);
            Rebuild();
            Haptic(.2f);
            App::PlaySoundEffect(SoundEffect::Focus);
        }
    } else if (row.set) {
        if (side) row.set(Clamp(row.bar + side / (m_category==Style?2.f:15.f)));
        m_device.SaveBrightness();
    } else if (c.GotDown(Button::A) && row.act) {
        App::PlaySoundEffect(SoundEffect::Focus);
        row.act();
    } else if (side < 0) {
        if(m_detail) Detail(0); else m_in_pane=false;
    }
}

void Launcher::UpdateTouch(TouchInfo* t) {
    const float x = t->cur.x, y = t->cur.y, from_x = t->initial.x, from_y = t->initial.y;
    const float dx = x - from_x, dy = y - from_y;
    // from where the edges of the screen start a gesture, and how far it goes.
    constexpr float EDGE = 30, STATUS = 54, BACK = 80, HOME = 90;

    if (t->is_touching && !m_touching) {
        m_touch_start = m_now;
        m_drag = Drag::None;
        m_drag_ready = false;
        m_long_press = false;
        // a touch stops what still moves.
        if (m_flung) m_pane_target = m_pane_scroll, m_drawer_target = m_drawer_scroll;
        m_flung = false;
        m_fling = 0;
        m_fling_at = m_drawer.to > 0 ? m_drawer_scroll : m_pane_scroll;
        m_resize.clear();
        if (m_edit && !m_locked && m_current.empty()) {
            float px = from_x, py = from_y;
            OnPage(px, py);
            for (const auto& cell : m_cells) {
                if (cell.dock || cell.page != m_page || cell.item.kind != Kind::Folder || !SizeHandle(cell).Has(px, py)) continue;
                m_resize = cell.item.id;
                m_focus = cell.key;
                m_long_press = true;
            }
        }
    }

    const bool settings = m_current == SETTINGS, window = !m_current.empty();
    const bool home = !m_locked && !window && m_folder.empty() && m_drawer.to <= 0 && m_panel.to <= 0;
    // a tick when letting go would do it, and when it would not any more.
    const auto ready = [this](bool is) {
        if (is != m_drag_ready) Haptic(is ? .45f : .2f);
        m_drag_ready = is;
    };

    // a finger on the screen while the controller moves something: it lets go.
    if (m_carry.active && m_carry.pad && t->is_touching) {
        Drop();
        m_drag = Drag::Dead;
        m_long_press = true;
    }
    if (m_carry.lifted && !m_carry.pad) {
        if (t->is_touching) {
            if (!m_carry.active && std::hypot(dx, dy) > 14) {
                m_drag = Drag::Carry;
                StartCarry(false);
            }
            if (m_carry.active) Hover(x, y);
        } else if (m_carry.active) {
            Drop();
            m_drag = Drag::None;
        } else {
            // held, but not moved.
            const auto item = std::exchange(m_carry, {}).item;
            if (item.kind == Kind::App && !m_edit) {
                ShowOptions(item.id);
            } else {
                SetEdit(true);
            }
        }
        m_touching = t->is_touching;
        return;
    }

    if (t->is_touching) {
        if (m_drag == Drag::None && t->is_scroll) {
            const bool side = std::abs(dx) > std::abs(dy);
            m_drag = Drag::Dead;
            const auto slide = [this](const Rect& box, const std::function<void(float)>& set) {
                m_drag = Drag::Slider;
                m_slide = set;
                m_slide_box = box;
            };
            if (!m_resize.empty()) {
                m_drag = Drag::Resize;
            } else if (m_locked) {
                if (!side && dy < 0) m_drag = Drag::Lock;
            } else if (m_long_press || (window && !settings)) {
                // nothing to drag.
            } else if (side && m_back.Get() && CanBack() && (from_x < EDGE ? dx > 0 : from_x > W - EDGE && dx < 0)) {
                m_drag = Drag::Back;
                m_arrow_right = from_x > W / 2;
                m_arrow_y = std::clamp(from_y, 90.f, H - 90);
            } else if (!side && dy < 0 && from_y > H - EDGE && (CanBack() || m_page > 0)) {
                m_drag = Drag::Home;
            } else if (!side && dy > 0 && from_y < STATUS && !m_edit && m_panel.to <= 0) {
                const bool left = from_x < W / 2;
                if (left != (m_swap.Get() != 0)) {
                    m_drag = Drag::LockPull;
                    m_lock_cover = true;
                } else {
                    m_drag = Drag::PanelOpen;
                    m_power = m_tile_edit = false;
                    m_panel_focus = 6;
                }
            } else if (m_panel.to > 0) {
                const auto tiles = PanelTiles();
                for (const auto& tile : tiles) {
                    if (side && tile.set && tile.available && tile.box.Has(from_x, from_y)) slide(tile.box, tile.set);
                }
                if (m_drag == Drag::Dead && !side && dy < 0) m_drag = Drag::PanelClose;
            } else if (settings) {
                if (side) {
                    const auto rows = Rows(m_category);
                    const auto boxes = LayoutRows(rows);
                    for (size_t i = 0; i < rows.size(); i++) {
                        const auto& b = boxes[i].box;
                        if (rows[i].set && b.Has(from_x, from_y)) slide({b.x + 22, b.y, b.w - 44, b.h}, rows[i].set);
                    }
                } else if (from_x > 470) {
                    m_drag = Drag::Pane;
                    m_drag_from = m_pane_scroll;
                } else {
                    m_drag = Drag::List;
                    m_drag_from = m_list_scroll;
                }
            } else if (m_drawer.to > 0) {
                if (!side) {
                    m_drag = dy > 0 && (m_drawer_scroll <= 1 || from_y < 130) ? Drag::DrawerClose : Drag::DrawerScroll;
                    m_drag_from = m_drawer_scroll;
                }
            } else if (m_folder.empty() && side) {
                m_drag = Drag::Pages;
                m_drag_from = m_scroll;
            } else if (m_folder.empty() && !m_edit) {
                m_drag = dy < 0 ? Drag::DrawerOpen : Drag::PanelOpen;
                if (dy < 0) {
                    m_drawer_start = -100;
                    m_drawer_scroll = m_drawer_target = 0;
                    m_drawer_focus = 0;
                } else {
                    m_power = m_tile_edit = false;
                    m_panel_focus = 6;
                }
            }
        } else if (m_drag == Drag::None && !m_locked && !window && m_panel.to <= 0 && !m_long_press && m_now - m_touch_start > .45) {
            m_long_press = true;
            if (Lift(x, y)) {
                Haptic(.6f);
            } else if (home && !m_edit) {
                Haptic(.6f);
                SetEdit(true);
            }
        }

        const auto fling = [this](float at) {
            if (m_dt > 0) m_fling = Lerp(m_fling, (at - m_fling_at) / std::max(m_dt, .008f), .4f);
            m_fling_at = at;
        };
        switch (m_drag) {
            case Drag::Pages: m_scroll = std::clamp(m_drag_from - dx / W, -.15f, m_page_count - .85f); break;
            case Drag::DrawerOpen: m_drawer.Set(std::clamp(-dy / (H * .6f), .001f, 1.f)); break;
            case Drag::DrawerClose: m_drawer.Set(std::clamp(1 - dy / (H * .6f), .001f, 1.f)); break;
            case Drag::DrawerScroll: m_drawer_scroll = m_drawer_target = std::clamp(m_drag_from - dy, 0.f, DrawerHeight()); fling(m_drawer_scroll); break;
            case Drag::PanelOpen: m_panel.Set(std::clamp(dy / (H * .6f), .001f, 1.f)); break;
            case Drag::PanelClose: m_panel.Set(std::clamp(1 + dy / (H * .6f), .001f, 1.f)); break;
            case Drag::Lock: m_lock.Set(Clamp(-dy / H)); break;
            case Drag::LockPull: m_lock.Set(Clamp(1 - dy / H)); break;
            case Drag::Pane: m_pane_scroll = m_pane_target = std::clamp(m_drag_from - dy, 0.f, PaneHeight()); fling(m_pane_scroll); break;
            case Drag::List: m_list_scroll = m_list_target = std::clamp(m_drag_from - dy, 0.f, ListHeight()); break;
            case Drag::Resize:
                if (const auto cell = FindCell("f:" + m_resize)) {
                    // to the cell that is under the finger.
                    float px = x, py = y;
                    OnPage(px, py);
                    const auto& f = m_folders[m_resize];
                    const float one = cell->box.w / f.w;
                    const int w = std::clamp<int>(std::lround((px - cell->box.x) / one + .08f), 1, 4), h = std::clamp<int>(std::lround((py - cell->box.y) / ROW_H + .08f), 1, 2);
                    if (w != f.w || h != f.h) ResizeFolder(std::string{m_resize}, w, h);
                }
                break;
            case Drag::Slider: m_slide(Clamp((x - m_slide_box.x) / m_slide_box.w)); break;
            case Drag::Back: {
                const float far = std::max(0.f, m_arrow_right ? -dx : dx);
                m_arrow.Set(far / BACK);
                ready(far >= BACK);
                break;
            }
            case Drag::Home:
                if (settings && m_panel.to <= 0 && !m_windows.empty()) {
                    // the window gets smaller in the hand.
                    auto& w = m_windows.back();
                    const float s = std::clamp(1 + dy / H * .85f, .4f, 1.f);
                    w.running = false;
                    w.splash = 0;
                    w.alpha = 1;
                    w.cur = {(W - W * s) / 2 + dx * .5f, (H - H * s) * .42f, W * s, H * s, std::min(40.f, (1 - s) * 260)};
                }
                ready(dy < -HOME);
                break;
            default: break;
        }
    } else if (m_touching) {
        const bool fast = m_now - m_touch_start < .26;
        switch (m_drag) {
            case Drag::Pages: {
                int page = std::lround(m_scroll);
                if (std::abs(dx) > 60 && m_now - m_touch_start < .35) page = std::lround(m_drag_from) + (dx < 0 ? 1 : -1);
                SetPage(page);
                break;
            }
            case Drag::DrawerOpen:
                if (m_drawer.to > .3f || fast) {
                    m_drawer.To(1, m_now, .4f * Speed(), EASE_DRAWER);
                    Haptic(.2f);
                } else {
                    CloseDrawer();
                }
                break;
            case Drag::DrawerClose:
                if (m_drawer.to < .75f || fast) CloseDrawer();
                else m_drawer.To(1, m_now, .4f * Speed(), EASE);
                break;
            case Drag::PanelOpen: {
                const bool open = m_panel.to > .25f || fast;
                SetPanel(open);
                if (open) Haptic(.2f);
                break;
            }
            case Drag::PanelClose: SetPanel(m_panel.to >= .75f && !fast); break;
            case Drag::Lock:
                if (m_lock.to > .15f || fast) Unlock();
                else m_lock.To(0, m_now, .4f * Speed(), EASE);
                break;
            case Drag::LockPull:
                if (m_lock.to < .72f || fast) {
                    Haptic(.3f);
                    PullLock();
                } else {
                    m_lock.To(1, m_now, .3f * Speed(), EASE);
                }
                break;
            case Drag::Slider: m_device.SaveBrightness(); break;
            case Drag::DrawerScroll:
            case Drag::Pane:
                // it goes on for a while.
                if (std::abs(m_fling) > 250) {
                    auto& to = m_drag == Drag::Pane ? m_pane_target : m_drawer_target;
                    to = std::clamp(to + m_fling * .42f, 0.f, m_drag == Drag::Pane ? PaneHeight() : DrawerHeight());
                    m_flung = true;
                }
                break;
            case Drag::Back:
                m_arrow.To(0, m_now, .24f, EASE);
                if (m_drag_ready) {
                    m_pad = false;
                    Back();
                }
                break;
            case Drag::Home:
                if (m_drag_ready || fast) {
                    if (CanBack()) GoHome();
                    else SetPage(0);
                } else if (settings && m_panel.to <= 0 && !m_windows.empty()) {
                    // back to the full screen.
                    auto& w = m_windows.back();
                    w.from = w.cur;
                    w.to = {0, 0, W, H, 0};
                    w.x = w.v = w.splash = w.splash0 = w.splash_len = w.fade_len = 0;
                    w.k = 300;
                    w.c = 34;
                    w.stop_at = 2;
                    w.running = true;
                    w.closing = false;
                    w.done = {};
                }
                break;
            default: break;
        }
        m_drag = Drag::None;
    }
    m_touching = t->is_touching;

    if (t->is_clicked && !m_long_press) Tap(x, y);
}

void Launcher::Tap(float x, float y) {
    if (m_locked) return;

    if (m_panel.to > 0) {
        const auto tiles = PanelTiles();
        for (size_t i = 0; i < tiles.size(); i++) {
            const auto& tile = tiles[i];
            if (!tile.box.Has(x, y)) continue;
            m_panel_focus = i;
            if (m_tile_edit && tile.id) {
                EditTile(tile.id, 0);
            } else if (tile.available && tile.set) {
                // on its icon the sound goes off.
                if (tile.act && x > tile.box.x + tile.box.w - 58) tile.act();
                else tile.set(Clamp((x - tile.box.x) / tile.box.w));
                m_device.SaveBrightness();
            } else if (tile.available && tile.act) {
                tile.act();
            }
            return;
        }
        if (!PanelBox(tiles).Has(x, y)) SetPanel(false);
        return;
    }

    if (m_current == SETTINGS) {
        if(m_category==Apps && m_game_id && x<620&&y<126){GameDetails(0);return;}
        if(m_category==Apps&&!m_game_id&&m_info_id.empty()&&y>=116&&y<180&&x>=500){
            SwitchTab(x>=864);return;
        }
        if(m_category==Apps&&!m_info_id.empty() && y<126 && x<620){AppDetails("");return;}
        if(m_category==Style && m_detail){
            if(y<126 && x>1020){Detail(0,true);return;}
            if((y<126 && x<610)){Detail(0);return;}
            if(x<472 && m_detail>=6)return;
        }
        if (x < 220 && y < LIST_Y - 4) {
            CloseApp();
            return;
        }
        for (int i = 0; i < CATEGORY_COUNT; i++) {
            if (CategoryBox(i).Has(x, y)) {
                if(m_detail) Detail(0);
                if(!m_info_id.empty())AppDetails("");
                m_game_id=0;
                m_category = i;

                m_in_pane = false;
                m_pane_scroll = m_pane_target = 0;
                return;
            }
        }
        if(m_category==Style && !m_detail && y>=126 && y<304 && x>=500){
            m_style_lock=x<860; m_row=m_part=0; m_pane_scroll=m_pane_target=0;return;
        }
        if (y < PaneTop()) return;
        const auto rows = Rows(m_category);
        const auto boxes = LayoutRows(rows);
        for (size_t i = 0; i < rows.size(); i++) {
            for (size_t j = 0; j < boxes[i].parts.size(); j++) {
                if (!boxes[i].parts[j].Has(x, y)) continue;
                rows[i].Pick(j);
                Rebuild();
                Haptic(.2f);
                return;
            }
            if (rows[i].set && boxes[i].box.Has(x, y)) {
                rows[i].set(Clamp((x - boxes[i].box.x - 22) / (boxes[i].box.w - 44)));
                m_device.SaveBrightness();
                return;
            }
            if (rows[i].act && boxes[i].box.Has(x, y)) {
                rows[i].act();
                return;
            }
        }
        return;
    }
    if (!m_current.empty()) return;

    if (!m_folder.empty()) {
        if (m_folder_tween.to <= 0) return;
        const auto apps = m_folders[m_folder].apps;
        const auto panel = FolderPanel();
        for (size_t i = 0; i < apps.size(); i++) {
            const auto b = FolderCell(i);
            if (b.Has(x, y) && panel.Has(x, y)) {
                Activate(apps[i], FolderIcon(i));
                return;
            }
        }
        const auto chips = SizeChips();
        for (size_t i = 0; i < chips.size(); i++) {
            if (!chips[i].Has(x, y)) continue;
            ResizeFolder(m_folder, FOLDER_SIZES[i][0], FOLDER_SIZES[i][1]);
            return;
        }
        if (y < panel.y && y > panel.y - 80 && std::abs(x - W / 2) < 360) RenameFolder();
        else if (!panel.Has(x, y)) CloseFolder();
        return;
    }

    if (m_drawer.to > 0) {
        if (Rect{W / 2 - 340, 58, 680, 66}.Has(x, y)) {
            Search();
            return;
        }
        for (size_t i = 0; i < m_drawer_items.size() && y > DRAWER_TOP; i++) {
            auto cell = DrawerCell(i);
            cell.y -= m_drawer_scroll;
            if (cell.Has(x, y)) {
                m_drawer_focus = i;
                auto from = DrawerIcon(i);
                from.y -= m_drawer_scroll;
                const auto id = m_drawer_items[i];
                Activate(id, from);
                return;
            }
        }
        return;
    }

    if(!m_edit&&!m_drawer_mode.Get()&&std::abs(x-W/2)<55&&y>=515&&y<DOCK_Y){
        OpenDrawer();return;
    }
    float page_x = x, page_y = y;
    if (m_edit) {
        const auto tools = EditTools();
        for (const auto& tool : tools) {
            if (tool.box.Has(x, y)) {
                tool.act();
                return;
            }
        }
        page_x = (x - W / 2) / EDIT_SCALE + W / 2;
        page_y = (y - EDIT_Y) / EDIT_SCALE + PAGE_Y;
    }
    for (const auto& each : m_cells) {
        if (!each.dock && each.page != m_page) continue;
        if (each.dock ? !each.box.Has(x, y) : !each.box.Has(page_x, page_y)) continue;
        const auto cell = each;
        m_focus = cell.key;
        if (m_edit) {
            ToggleSelected(cell);
        } else if (cell.item.kind == Kind::App) {
            Activate(cell.item.id, cell.icon);
        } else if (cell.item.kind == Kind::Folder) {
            const auto icons = FolderIcons(cell);
            const auto apps = m_folders[cell.item.id].apps;
            const bool tiny = m_folders[cell.item.id].w * m_folders[cell.item.id].h == 1;
            for (size_t i = 0; i < icons.size() && !tiny; i++) {
                // the last one is a number when there are more.
                if (icons[i].Has(x, y) && (i + 1 < icons.size() || icons.size() == apps.size())) {
                    Activate(apps[i], icons[i]);
                    return;
                }
            }
            OpenFolder(cell);
        } else {
            WidgetGallery();
        }
        return;
    }
}

#include "leylak_mist.inl"
#include "leylak_look.inl"
#include "leylak_draw.inl"
#include "leylak_carry.inl"
#include "leylak_update.inl"

} // namespace sphaira::ui::menu::homebrew
