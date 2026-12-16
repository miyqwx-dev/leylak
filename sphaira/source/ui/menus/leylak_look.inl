// the wallpapers of the user, and the clocks of the lock screen. a part of leylak.cpp.

// ---------------------------------------------------------------- wallpapers

namespace {

constexpr const char* WALL_DIR = "/config/sphaira/leylak_wallpapers";
// the first one after those that are drawn.
constexpr int WALL_OWN = 4;

auto IsPicture(std::string_view name) -> bool {
    const auto dot = name.rfind('.');
    if (dot == std::string_view::npos || name.starts_with('.')) return false;
    std::string end{name.substr(dot + 1)};
    std::ranges::transform(end, end.begin(), [](unsigned char c) { return std::tolower(c); });
    return end == "jpg" || end == "jpeg" || end == "png" || end == "bmp";
}

// reads a picture and cuts it to the shape of the screen.
auto ReadPicture(const fs::FsPath& path, int max_w, int max_h) -> ImageResult {
    std::vector<u8> data;
    if (R_FAILED(fs::FsNativeSd().read_entire_file(path, data))) return {};
    int w{}, h{};
    // an applet has little memory for a large one.
    const s64 limit = App::IsApplication() ? 26'000'000 : 9'000'000;
    if (!ImageGetDimensions(data, w, h) || w < 16 || h < 16 || s64(w) * h > limit) return {};
    auto image = ImageLoadFromMemory(data, data[0] == 0xFF && data[1] == 0xD8 ? ImageFlag_JPEG : ImageFlag_None);
    if (image.data.empty()) return {};

    const float ratio = float(max_w) / max_h;
    const int cut_w = std::min<int>(image.w, std::lround(image.h * ratio));
    const int cut_h = std::min<int>(image.h, std::lround(image.w / ratio));
    if (cut_w != image.w || cut_h != image.h) {
        const size_t left = (image.w - cut_w) / 2, top = (image.h - cut_h) / 2;
        for (int y = 0; y < cut_h; y++) {
            std::memmove(image.data.data() + size_t(y) * cut_w * 4, image.data.data() + ((top + y) * image.w + left) * 4, size_t(cut_w) * 4);
        }
        image.data.resize(size_t(cut_w) * cut_h * 4);
        image.w = cut_w;
        image.h = cut_h;
    }
    if (image.w > max_w) image = ImageResize(image.data, image.w, image.h, max_w, max_h);
    for (size_t i = 3; i < image.data.size(); i += 4) image.data[i] = 255;
    return image;
}

// a picture where only the brightness counts becomes one colour with an alpha.
auto ReadMask(NVGcontext* vg, const std::string& name) -> int {
    // it is only there while it is asked for.
    if (R_FAILED(romfsInit())) return -1;
    ON_SCOPE_EXIT(romfsExit());
    auto image = ImageLoadFromFile(("romfs:/leylak/" + name + ".png").c_str());
    if (image.data.empty()) return -1;
    for (size_t i = 0; i + 3 < image.data.size(); i += 4) {
        image.data[i + 3] = image.data[i];
        image.data[i] = image.data[i + 1] = image.data[i + 2] = 255;
    }
    const int out = nvgCreateImageRGBA(vg, image.w, image.h, 0, image.data.data());
    return out > 0 ? out : -1;
}

auto WallPath(const std::string& name) -> fs::FsPath {
    return (std::string{WALL_DIR} + "/" + name).c_str();
}

} // namespace

auto Launcher::OwnWall() -> bool {
    return m_wall.Get() >= WALL_OWN && !m_wall_file.Get().empty();
}

auto Launcher::WallInk() -> NVGcolor {
    if (!OwnWall()) return m_wall_theme[0].ink;
    return m_wall_light > .62f ? nvgRGB(24, 20, 28) : White();
}

void Launcher::ScanWalls() {
    m_walls.clear();
    fs::FsNativeSd fs;
    fs::Dir dir;
    std::vector<FsDirectoryEntry> entries;
    if (R_SUCCEEDED(fs.OpenDirectory(WALL_DIR, FsDirOpenMode_ReadFiles, &dir)) && R_SUCCEEDED(dir.ReadAll(entries))) {
        for (const auto& e : entries) if (IsPicture(e.name)) m_walls.emplace_back(e.name);
    }
    std::ranges::sort(m_walls);
    if (m_walls.size() > 20) m_walls.resize(20);
    if (OwnWall() && !std::ranges::contains(m_walls, std::string{m_wall_file.Get()})) m_wall.Set(0);
}

void Launcher::PickWall(int i) {
    if (i < WALL_OWN) {
        m_wall.Set(i);
    } else if (i - WALL_OWN < int(m_walls.size())) {
        m_wall_file.Set(m_walls[i - WALL_OWN]);
        m_wall.Set(WALL_OWN);
    }
}

void Launcher::AddWall(const fs::FsPath& path) {
    const auto image = ReadPicture(path, 1920, 1080);
    if (image.data.empty()) {
        Say("Resim açılamadı ya da çok büyük");
        return;
    }
    const auto jpg = ImageConvertToJpg(image.data, image.w, image.h);
    fs::FsNativeSd fs;
    fs.CreateDirectoryRecursively(WALL_DIR);
    ScanWalls();
    int n = 1;
    std::string name;
    do {
        name = "duvar" + std::to_string(n++) + ".jpg";
    } while (fs.FileExists(WallPath(name)));
    if (jpg.data.empty() || R_FAILED(fs.write_entire_file(WallPath(name), jpg.data))) {
        Say("Duvar kağıdı kaydedilemedi");
        return;
    }
    m_wall_file.Set(name);
    m_wall.Set(WALL_OWN);
    ScanWalls();
    Say("Duvar kağıdı eklendi");
}

void Launcher::RemoveWall() {
    static constexpr auto ask = "Silmek için bir kez daha bas";
    if (m_message != ask || m_now > m_island_end) {
        Say(ask);
        return;
    }
    const std::string name = m_wall_file.Get();
    fs::FsNativeSd().DeleteFile(WallPath(name));
    m_wall.Set(0);
    m_wall_file.Set("");
    m_wall_loaded.clear();
    if (const auto it = m_wall_thumbs.find(name); it != m_wall_thumbs.end()) {
        if (it->second > 0) nvgDeleteImage(App::GetVg(), it->second);
        m_wall_thumbs.erase(it);
    }
    ScanWalls();
    Say("Duvar kağıdı silindi");
}

// the picture itself, and the colour that stands out in it.
void Launcher::LoadWall() {
    const std::string name = OwnWall() ? std::string{m_wall_file.Get()} : "";
    if (name.empty() || name == m_wall_loaded) return;
    m_wall_loaded = name;
    if (m_wall_image > 0) nvgDeleteImage(m_vg, m_wall_image);
    m_wall_image = 0;
    const auto image = ReadPicture(WallPath(name), 1920, 1080);
    if (image.data.empty()) {
        m_wall.Set(0);
        m_wall_loaded.clear();
        Say("Duvar kağıdı açılamadı");
        return;
    }
    m_wall_image = nvgCreateImageRGBA(m_vg, image.w, image.h, 0, image.data.data());

    float hues[36]{}, light = 0;
    int count = 0;
    for (size_t i = 0; i + 3 < image.data.size(); i += 4 * 211) {
        const auto [hue, chroma, tone] = theme::ToLch(image.data[i], image.data[i + 1], image.data[i + 2]);
        light += tone / 100;
        count++;
        // what is grey, or too dark to see its colour, does not count.
        if (chroma > 10 && tone > 12) hues[int(hue / 10) % 36] += std::min(chroma, 60.f);
    }
    m_wall_bright = count ? light / count : 0;
    float best = 0;
    m_wall_hue = 262;
    for (int i = 0; i < 36; i++) {
        const float v = hues[(i + 35) % 36] * .6f + hues[i] + hues[(i + 1) % 36] * .6f;
        if (v > best) {
            best = v;
            m_wall_hue = i * 10 + 5;
        }
    }
}

// a small picture of one, for the settings. one is read in a frame.
auto Launcher::WallThumb(const std::string& name) -> int {
    if (const auto it = m_wall_thumbs.find(name); it != m_wall_thumbs.end()) return it->second;
    App::GetApp()->m_active_frame = true;
    if (m_thumb_read) return 0;
    m_thumb_read = true;
    const auto image = ReadPicture(WallPath(name), 320, 180);
    const int out = image.data.empty() ? -1 : nvgCreateImageRGBA(m_vg, image.w, image.h, 0, image.data.data());
    return m_wall_thumbs[name] = out > 0 ? out : -1;
}

// the wallpaper that is chosen.
void Launcher::DrawWall(const Rect& r) {
    LoadWall();
    if (!OwnWall() || m_wall_image <= 0) {
        DrawWallpaper(m_wall.Get(), r, m_night.Get());
        return;
    }
    // it covers the rect, whatever the shape of that is.
    const float w = std::max(r.w, r.h * 16 / 9), h = w * 9 / 16;
    Fill(r, nvgImagePattern(m_vg, r.x + (r.w - w) / 2, r.y + (r.h - h) / 2, w, h, 0, m_wall_image, 1));
    const float dim = m_night.Get() ? .3f : .04f;
    m_wall_light = m_wall_bright * (1 - dim);
    Fill(r, nvgRGBAf(0, 0, 0, dim));
}

// ---------------------------------------------------------------- clocks

auto Launcher::FaceIndex() -> int {
    return std::clamp<int>((m_widget_render||(m_detail==7&&m_mist_tile))?m_widget_face.Get():m_face.Get(), 0, std::size(clocks::FACES));
}

// digits and colons in the face that is chosen. height is that of a digit.
auto Launcher::Digits(const std::string& text, float x, float cy, float height, NVGcolor c, float align) -> float {
    const int face = FaceIndex();
    if (face && m_face_loaded != face) {
        if (m_face_image > 0) nvgDeleteImage(m_vg, m_face_image);
        m_face_image = ReadMask(m_vg, clocks::FACES[face - 1].id);
        m_face_loaded = face;
    }
    if (!face || m_face_image <= 0) {
        // the font of the console: a digit is about .72 of its size.
        const float size = height / .715f;
        nvgFontSize(m_vg, size);
        nvgTextAlign(m_vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        float bounds[4];
        nvgTextBounds(m_vg, 0, 0, text.c_str(), nullptr, bounds);
        const float w = bounds[2] - bounds[0];
        Text(x - w * align, cy, size, c, text);
        return w;
    }
    const auto& f = clocks::FACES[face - 1];
    const float s = height / clocks::INK, gap = 24 * s;
    float w = -gap;
    const auto index = [](char ch) { return ch == ':' ? 10 : ch - '0'; };
    for (const char ch : text) w += f.widths[index(ch)] * s + gap;
    float at = x - w * align;
    for (const char ch : text) {
        const int i = index(ch), col = i % clocks::COLS, row = i / clocks::COLS;
        const float cw = f.cell * s, height_all = clocks::CELL_H * s;
        const float left = at - (f.cell - f.widths[i]) / 2 * s, top = cy - height_all / 2;
        auto paint = nvgImagePattern(m_vg, left - col * cw, top - row * height_all, cw * clocks::COLS, height_all * clocks::ROWS, 0, m_face_image, 1);
        paint.innerColor = paint.outerColor = c;
        Fill({left + 1, top + 1, cw - 2, height_all - 2, 0}, paint);
        at += f.widths[i] * s + gap;
    }
    return w;
}

// the clock of the lock screen, in one of its arrangements.
void Launcher::DrawClock(int clock) {
    Layer dial{*this};
    if(clock<0) {
        nvgTranslate(m_vg,W/2,0);
        nvgScale(m_vg,.88f+.12f*m_width.Get(),1);
        nvgTranslate(m_vg,-W/2,0);
    }
    if (clock < 0) clock = std::max<int>(0, m_clock.Get());
    constexpr int centre = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
    const auto ink = m_mist_tile && !m_widget_render ? m_theme.ink : WallInk();
    const auto& t = m_data.tm;
    const auto date = DateText(t);
    const NVGcolor colours[]{m_theme.primary, m_theme.third, ink};
    const int tint = std::clamp<int>((m_widget_render||(m_detail==7&&m_mist_tile))?m_widget_tint.Get():m_face_colour.Get(), 0, 2);
    auto c = colours[tint];
    // a picture may be light in the dark theme, and dark in the light one.
    if (OwnWall() && tint < 2 && (!m_mist_tile||m_widget_render)) c = theme::Tone(m_theme.hue + tint * 60, 36, m_wall_light > .62f ? 35 : 85);
    char text[8];
    const auto two = [&](int v) {
        std::snprintf(text, sizeof(text), "%02d", v);
        return std::string{text};
    };
    const auto hour = two(t.tm_hour), minute = two(t.tm_min), time = hour + ":" + minute;
    const auto hand = [&](float x, float y, float turn, float from, float to, float width, NVGcolor colour) {
        const float a = turn * 2 * NVG_PI - NVG_PI / 2;
        nvgBeginPath(m_vg);
        nvgMoveTo(m_vg, x + std::cos(a) * from, y + std::sin(a) * from);
        nvgLineTo(m_vg, x + std::cos(a) * to, y + std::sin(a) * to);
        nvgLineCap(m_vg, NVG_ROUND);
        nvgStrokeWidth(m_vg, width);
        nvgStrokeColor(m_vg, colour);
        nvgStroke(m_vg);
    };
    const auto cookie = [&](float x, float y, float r, int sides, NVGcolor colour) {
        Cookie(x, y, r, sides, sides > 9 ? .045f : .05f);
        nvgFillColor(m_vg, colour);
        nvgFill(m_vg);
    };
    const float minutes = t.tm_min / 60.f, hours = (t.tm_hour % 12 + minutes) / 12;

    if (clock >= CLOCKS) {
        DrawMist(clock - CLOCKS, {250, 76, 780, 446}, 6.5f, true);
        return;
    }
    switch (clock) {
        case 1:
            Digits(time, W / 2, 270, 220, c);
            Text(W / 2, 430, 28, ink, date, centre);
            break;
        case 2:
            Digits(hour, 90, 186, 160, c, 0);
            Digits(minute, 90, 374, 160, c, 0);
            Text(90, 492, 28, ink, date);
            break;
        case 3:
            Digits(time, 90, 156, 130, c, 0);
            Text(90, 264, 28, ink, date);
            break;
        case 4:
            cookie(776, 344, 132, 9, m_theme.third_box);
            cookie(560, 228, 188, 12, m_theme.primary_box);
            Digits(hour, 560, 228, 148, m_theme.on_primary_box);
            Digits(minute, 782, 354, 90, m_theme.on_third_box);
            Text(W / 2, 512, 24, ink, date, centre);
            break;
        case 5: {
            const float x = W / 2, y = 262;
            cookie(x, y, 210, 12, m_theme.primary_box);
            for (int i = 0; i < 12; i++) hand(x, y, i / 12.f, i % 3 ? 168 : 158, 174, i % 3 ? 5 : 9, m_theme.on_primary_box);
            hand(x, y, hours, 0, 92, 26, m_theme.primary);
            hand(x, y, minutes, 0, 142, 15, m_theme.on_primary_box);
            hand(x, y, t.tm_sec / 60.f, 0, 150, 4, m_theme.third);
            Fill({x - 9, y - 9, 18, 18, 9}, m_theme.third);
            Text(x, 512, 24, ink, date, centre);
            break;
        }
        case 6: {
            const float x = W / 2, y = 268;
            Digits("12", x, y - 170, 70, c);
            Digits("6", x, y + 170, 70, c);
            Digits("3", x + 204, y, 70, c);
            Digits("9", x - 204, y, 70, c);
            hand(x, y, hours, 0, 76, 30, m_theme.third);
            hand(x, y, minutes, 0, 122, 18, ink);
            Text(x, 512, 24, ink, date, centre);
            break;
        }
        case 7: {
            // as it is said.
            Text(90, 120, 30, ink, leylak_lang::Turkish() ? "Saat" : "It's");
            Text(86, 218, 124, c, homebrew::Say(t.tm_hour));
            Text(86, 352, 124, ink, t.tm_min ? homebrew::Say(t.tm_min) : "tam");
            Text(90, 460, 28, ink, date);
            break;
        }
        case 8: {
            // the colours of a code editor.
            const bool night = OwnWall() ? m_wall_light <= .62f : m_theme.night;
            const auto shade = [&](float hue) { return theme::Tone(hue, 48, night ? 80 : 40); };
            const auto word = shade(320), number = shade(60), string = shade(145), name = shade(262);
            float x = 90, y = 136;
            const auto put = [&](NVGcolor colour, const std::string& in) {
                const auto s = Tr(in);
                Text(x, y, 38, colour, s);
                nvgFontSize(m_vg, 38);
                nvgTextAlign(m_vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
                x += nvgTextBounds(m_vg, 0, 0, s.c_str(), nullptr, nullptr);
            };
            const auto line = [&](int indent) {
                x = 90 + indent * 60;
                y += 58;
            };
            put(word, "#include "); put(string, "<leylak.h>"); line(0);
            put(word, "int "); put(name, "saat"); put(ink, "() {"); line(1);
            put(word, "int "); put(ink, "saat = "); put(number, std::to_string(t.tm_hour)); put(ink, ";"); line(1);
            put(word, "int "); put(ink, "dakika = "); put(number, std::to_string(t.tm_min)); put(ink, ";"); line(1);
            put(word, "return "); put(string, "\"" + date + "\""); put(ink, ";"); line(0);
            put(ink, "}");
            break;
        }
        default:
            Text(W / 2, 92, 26, ink, date, centre);
            Digits(hour, W / 2, 222, 168, c);
            Digits(minute, W / 2, 416, 168, c);
            break;
    }
}

// hides what is outside of the round corners.
void Launcher::Corners(const Rect& r, NVGcolor c) {
    nvgBeginPath(m_vg);
    nvgRect(m_vg, r.x - 1, r.y - 1, r.w + 2, r.h + 2);
    nvgRoundedRect(m_vg, r.x, r.y, r.w, r.h, r.r);
    nvgPathWinding(m_vg, NVG_HOLE);
    nvgFillColor(m_vg, c);
    nvgFill(m_vg);
}

// the lock screen as a small picture, and what is chosen.
void Launcher::DrawClockPreview(const Rect& r) {
    const float s = r.h / H;
    const Rect screen{r.x, r.y, W * s, r.h, 20};
    {
        Layer layer{*this};
        nvgIntersectScissor(m_vg, screen.x, screen.y, screen.w, screen.h);
        nvgTranslate(m_vg, screen.x, screen.y);
        nvgScale(m_vg, s, s);
        DrawWall(WallRect());
        DrawClock();
    }
    Corners(screen, m_theme.low);
    const float x = screen.x + screen.w + 30;
    const int face = FaceIndex(), type = std::max<int>(0, m_clock.Get());
    static constexpr const char* names[]{"Üst üste", "Tek satır", "Köşe", "Köşe tek", "Balon", "Analog", "Rakamlı", "Yazıyla", "Kod"};
    const bool no_face = type == 5 || type > 6;
    Text(x, r.y + r.h / 2 - 18, 32, m_theme.ink, type < CLOCKS ? names[type] : MistName(type - CLOCKS), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, r.x + r.w - x);
    Text(x, r.y + r.h / 2 + 20, 20, m_theme.soft, type >= CLOCKS ? "Project Mist" : no_face ? "Kendi yazısı" : face ? "Yüz: " + std::string{clocks::FACES[face - 1].name} : "Yüz: Leylak");
}

void Launcher::DrawFace(int face, const Rect& r, bool on) {
    Fill(r, on ? m_theme.primary : m_theme.highest);
    const auto c = on ? m_theme.on_primary : m_theme.ink;
    constexpr int centre = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
    if (!face) {
        Text(r.x + r.w / 2, r.y + r.h / 2, 34, c, "10:28", centre);
        return;
    }
    if (!m_faces_image) m_faces_image = ReadMask(m_vg, "onizleme");
    if (m_faces_image <= 0) {
        Text(r.x + r.w / 2, r.y + r.h / 2, 14, c, clocks::FACES[face - 1].name, centre, r.w - 8);
        return;
    }
    const float w = r.w, h = w * clocks::THUMB_H / clocks::THUMB_W, y = r.y + (r.h - h) / 2;
    const int col = (face - 1) % clocks::THUMB_COLS, row = (face - 1) / clocks::THUMB_COLS;
    auto paint = nvgImagePattern(m_vg, r.x - col * w, y - row * h, w * clocks::THUMB_COLS, h * clocks::THUMB_ROWS, 0, m_faces_image, 1);
    paint.innerColor = paint.outerColor = c;
    Fill({r.x + 2, std::max(y, r.y) + 1, w - 4, std::min(h, r.h) - 2, 0}, paint);
}
