#pragma once

#include "nanovg.h"
#include "ui/types.hpp"
#include "ui/menus/menu_base.hpp"
#include "option.hpp"
#include "image.hpp"
#include "nro.hpp"
#include "ui/menus/leylak_clocks.hpp"
#include "ui/menus/leylak_device.hpp"
#include "ui/menus/leylak_theme.hpp"

#include <functional>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace sphaira::ui::menu::homebrew {

struct Menu;

// the phone style home screen of the homebrew menu, in material 3: lock screen,
// pages with folders, dock, drawer, quick settings, settings and gestures.
struct Launcher {
    explicit Launcher(Menu& menu);
    ~Launcher();

    void Update(Controller* controller, TouchInfo* touch);
    void Draw(NVGcontext* vg);

    // the homebrew list was scanned, filtered or sorted.
    void OnEntriesChanged();
    // the icon of a homebrew was decoded: its colour is used behind it.
    void OnIcon(const fs::FsPath& path, const ImageResult& image);

private:
    struct Rect {
        float x{}, y{}, w{}, h{}, r{};
        auto Has(float px, float py) const -> bool {
            return px >= x && px <= x + w && py >= y && py <= y + h;
        }
    };

    struct Tween {
        float from{}, to{};
        double start{};
        float time{};
        const float* curve{};

        auto Get(double now) const -> float;
        void To(float v, double now, float seconds, const float* ease);
        void Set(float v) { from = to = v; time = 0; }
        auto Busy(double now) const -> bool { return time > 0 && now < start + time; }
    };

    enum class Kind : u8 { App, Folder, Clock };
    struct Item {
        Kind kind{};
        std::string id{};
    };
    struct Folder {
        std::string name{};
        std::vector<std::string> apps{};
        // how many cells it takes.
        int w{2}, h{2};
    };
    // an item where it is on its page.
    struct Cell {
        Item item{};
        std::string key{};
        int page{};
        bool dock{};
        Rect box{};
        Rect icon{};
    };

    // a font of the clocks of Mist: how its lines are in Android, and how much
    // the one that is drawn has to be stretched for that.
    struct MistFont {
        std::string file{}, own{};
        float asc{}, desc{}, top{}, bottom{}, wide{1}, tall{1}, cap{};
        int handle{};
        bool is_own{};
    };
    // a view of their layouts.
    struct MistNode {
        char kind{};
        float w{}, h{}, m[4]{}, p[4]{};
        char g[2]{'-', '-'}, lg[2]{'-', '-'};
        bool vertical{}, upper{}, tight{};
        float weight{}, alpha{1}, turn{}, min_w{}, min_h{}, size{14}, spacing{};
        std::string back{}, id{}, below{}, above{}, after{}, align{}, icon{}, colour{"i"}, font{}, text{};
        std::vector<int> children{};
        // what comes out of it.
        float x{}, y{}, mw{}, mh{};
    };
    struct MistClock {
        std::string name{};
        std::vector<MistNode> nodes{};
    };

    struct Window {
        std::string id{};
        Rect from{}, to{}, cur{};
        float x{}, v{}, k{}, c{};
        bool running{}, closing{}, dead{}, fixed_splash{};
        float splash{1}, splash0{1}, splash_at{}, splash_len{1};
        float alpha{1}, alpha0{1}, fade_at{}, fade_len{};
        float stop_at{2};
        std::function<void()> done{};
    };

    struct Event {
        double time{};
        std::function<void()> run{};
    };

    struct Motion {
        float x{}, y{}, scale{1}, alpha{1};
    };

    enum class RowType : u8 { Choice, Button, Info, Bar, Wall, Colour, Switch, Slider, Face, Clock };
    struct Row {
        RowType type{};
        std::string title{};
        std::string value{};
        option::OptionLong* option{};
        std::vector<const char*> labels{};
        std::function<void()> act{};
        float bar{};
        bool on{};
        std::function<void(float)> set{};
        // how many are side by side, 0 for all.
        int columns{};
        // for what is more than the number of the option.
        int now{-1};
        std::function<void(int)> pick{};

        auto Value() const -> int { return std::clamp<int>(now >= 0 ? now : option->Get(), 0, labels.size() - 1); }
        void Pick(int i) const { if (pick) pick(i); else option->Set(i); }
    };
    struct RowBox {
        Rect box{};
        std::vector<Rect> parts{};
    };

    enum class TileType : u8 { Tool, Header, Slider, Small, Wide };
    struct Tile {
        Rect box{};
        const char* glyph{};
        std::string title{};
        std::string info{};
        bool on{};
        std::function<void()> act{};
        TileType type{};
        bool available{true};
        // its letter in the setting with the order of the tiles.
        char id{};
        float value{};
        std::function<void(float)> set{};
    };

    enum class Drag : u8 { None, Dead, Pages, DrawerOpen, DrawerScroll, DrawerClose, PanelOpen, PanelClose, Lock, LockPull, Back, Home, Slider, Pane, List, Resize, Carry };

    // what is moved on the home screen, and how it was before.
    struct Carry {
        Item item{};
        std::string key{};
        bool lifted{}, active{}, pad{}, remove{}, drawn{}, moved{};
        float x{}, y{}, grow{}, moved_x{}, moved_y{};
        // the item it makes a folder with.
        std::string into{};
        std::string dwell_key{};
        double dwell{};
        // the one it took the place of, and how often it did for a finger that rests.
        std::string target{};
        int tries{};
        std::vector<std::vector<Item>> pages{};
        std::vector<std::string> dock{};
        std::map<std::string, Folder> folders{};
        int page{};
    };

    // saves the nanovg state and multiplies the alpha until it goes.
    struct Layer {
        Layer(Launcher& owner, float alpha = 1.f);
        ~Layer();
        Launcher& m_owner;
        float m_previous;
    };

private:
    // model.
    auto Find(const std::string& id) -> NroEntry*;
    auto IsValid(const std::string& id) -> bool;
    auto Name(const std::string& id) -> std::string;
    void Load();
    void Save();
    void SetDefaultLayout();
    void Rebuild();
    void RebuildDrawer();
    auto FindCell(const std::string& key) -> const Cell*;
    auto IsOnHome(const std::string& id) const -> bool;
    void RemoveFromHome(const std::string& id);
    void ToggleHome(const std::string& id);

    // edit mode.
    void SetEdit(bool enable);
    void ToggleSelected(const Cell& cell);
    void Group();
    void RemoveSelected();
    void SortHome();
    void ToggleClock();
    void ToggleDock();
    void MoveFocused(int by);

    // moving.
    auto HoldA(const Controller& c) -> int;
    void OnPage(float& x, float& y);
    auto Lift(float x, float y) -> bool;
    void StartCarry(bool pad);
    void Reflow();
    auto PlaceOf(const Item& item, int page) -> int;
    void MoveTo(bool dock, int page, int index);
    void FlipCarry(int by);
    auto CanRemove() -> bool;
    void Hover(float x, float y);
    void Drop();
    void CancelCarry();
    void UpdateCarry(Controller& c);
    void DrawCarry();
    void DrawCarryTools();

    // wallpapers and clocks.
    auto OwnWall() -> bool;
    auto WallInk() -> NVGcolor;
    void ScanWalls();
    void PickWall(int i);
    void AddWall(const fs::FsPath& path);
    void RemoveWall();
    void LoadWall();
    auto WallThumb(const std::string& name) -> int;
    void DrawWall(const Rect& r);
    auto FaceIndex() -> int;
    auto Digits(const std::string& text, float x, float cy, float height, NVGcolor c, float align = .5f) -> float;
    // -1 for the one that is chosen.
    void DrawClock(int clock = -1);
    void LoadMist();
    auto FindFont(const std::string& name) -> MistFont&;
    auto MistText(const MistNode& n) -> std::string;
    auto MistWidth(const MistNode& n) -> float;
    auto MistBase(const MistNode& n) -> float;
    auto MistColour(const std::string& name, float under, bool text) -> NVGcolor;
    auto MistName(int index) -> const char*;
    void MistMeasure(std::vector<MistNode>& nodes, int index, float room_w, bool is_w, float room_h, bool is_h);
    void MistPlace(std::vector<MistNode>& nodes, int index, float x, float y, bool once);
    void MistBack(const MistNode& n, float& under);
    void MistDraw(std::vector<MistNode>& nodes, int index, float under, float largest);
    void MistInk(std::vector<MistNode>& nodes, int index, Rect& out);
    void DrawMist(int index, const Rect& room, float most, bool side);
    option::OptionLong m_widget_clock{SECTION,"widget_clock",-1};
    option::OptionLong m_widget_face{SECTION,"widget_face",0};
    option::OptionLong m_widget_tint{SECTION,"widget_tint",0};
    option::OptionLong m_widget_width{SECTION,"widget_width",1};
    bool m_widget_render{};
    void WidgetGallery();
    void WidgetDraw(const Rect& r);
    void DrawClockTile(int clock, const char* name, const Rect& r, bool on);
    void DrawClockPreview(const Rect& r);
    void Corners(const Rect& r, NVGcolor c);
    void DrawFace(int face, const Rect& r, bool on);

    // actions.
    void Activate(const std::string& id, const Rect& from);
    void OpenApp(const std::string& id, const Rect* from, bool preview);
    void CloseApp();
    void CloseWindow(const std::string& id);
    void Launch(const std::string& id);
    void ShowOptions(const std::string& id);
    void OpenFolder(const Cell& cell);
    void CloseFolder();
    void RenameFolder();
    // the size of a folder on the home screen.
    void ResizeFolder(const std::string& id, int w, int h);
    void NextSize(const std::string& id);
    void StayOn(const Item& item, int page, int place);
    void OpenDrawer();
    void CloseDrawer();
    void Search();
    void SetPanel(bool open);
    void LockScreen();
    // the lock screen comes down over what is open.
    void PullLock();
    // a step back, as the gesture from the sides and B do.
    auto CanBack() -> bool;
    void Back();
    void GoHome();
    void Haptic(float strength = .3f);
    void SetSwitch(option::OptionLong& option, bool on);
    void OpenSettings(int category);
    void Unlock();
    void Say(const std::string& text);

    // looks for a new version. it only tells that there is one: nothing is
    // downloaded until the user asks for it.
    void CheckUpdate(bool asked);
    void ParseUpdate(std::span<const u8> json);
    void InstallUpdate();
    void Preview();
    void PreviewLock();
    void SetPage(int page);

    // input.
    void UpdateTouch(TouchInfo* touch);
    void Tap(float x, float y);
    void UpdateHome(Controller& c);
    void UpdateDrawer(Controller& c);
    void UpdateFolder(Controller& c);
    void UpdatePanel(Controller& c);
    void UpdateSettings(Controller& c);
    static auto Navigate(const std::vector<Rect>& rects, int current, int dx, int dy) -> int;

    // geometry.
    auto Columns() -> int { return 6 + std::clamp<int>(m_cols.Get(), 0, 2); }
    // of an icon on a page and in the drawer.
    auto IconSize() -> float;
    auto WallRect() -> Rect;
    auto IconRadius(float size) -> float;
    auto FolderIcons(const Cell& cell) -> std::vector<Rect>;
    auto FolderPanel() -> Rect;
    auto FolderCell(int i) -> Rect;
    auto FolderIcon(int i) -> Rect;
    auto DrawerCell(int i) -> Rect;
    auto DrawerIcon(int i) -> Rect;
    auto DrawerHeight() -> float;
    auto HomeIcon(const std::string& id, Rect& out) -> bool;
    auto EditTools() -> std::vector<Tile>;
    auto PanelTiles() -> std::vector<Tile>;
    auto Rows(int category) -> std::vector<Row>;
    auto LayoutRows(const std::vector<Row>& rows) -> std::vector<RowBox>;
    auto PaneTop() -> float;
    auto PaneHeight() -> float;
    auto Part(const Row& row) -> int;
    auto PanelBox(const std::vector<Tile>& tiles) -> Rect;
    void EditTile(char id, int move);
    auto CategoryBox(int i) -> Rect;
    auto SizeChips() -> std::vector<Rect>;
    auto SizeHandle(const Cell& cell) -> Rect;
    static auto ListHeight() -> float;
    void ShowCategory();

    // animation.
    auto Speed() -> float;
    auto LockSpeed() -> float;
    void StepWindows(float dt);
    static auto Mix(const Rect& a, const Rect& b, float p, bool closing, int anim) -> Rect;
    auto Cascade(const Rect& box, bool dock) -> Motion;
    auto Bounce(const std::string& id) -> float;

    // drawing.
    void Fill(const Rect& r, NVGcolor c);
    void Fill(const Rect& r, const NVGpaint& p);
    void IconShape(const Rect& r);
    void Cookie(float cx, float cy, float radius, int sides, float depth, float turn = 0);
    void DrawSlider(const Rect& r, float value, const char* glyph, NVGcolor track, bool available);
    void DrawBack();
    void DrawGestureBar();
    void UpdateTheme();
    void Glyph(const char* path, float cx, float cy, float size, NVGcolor c);
    void Text(float x, float y, float size, NVGcolor c, const std::string& text, int align = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, float max_width = 0);
    void Icon(const std::string& id, const Rect& r);
    void Label(const std::string& text, float cx, float y, float width, NVGcolor c);
    void Ring(const Rect& r);
    void DrawWallpaper(int id, const Rect& r, bool dim);
    void DrawHome();
    void DrawCell(const Cell& cell);
    void DrawItem(const Cell& cell);
    void DrawDrawer();
    void DrawFolder();
    void DrawPanel();
    void DrawEditTools();
    void DrawWindow(Window& w);
    void DrawSettings();
    void DrawStatus();
    void DrawIsland();
    void DrawLock();
    auto LockWipes() -> bool;
    void DrawHints();
    auto Colours(const std::string& id) -> std::pair<NVGcolor, NVGcolor>;

private:
    static constexpr const char* SECTION = "homebrew";

    Menu& m_menu;
    NVGcontext* m_vg{};
    float m_alpha{1};
    float m_base_scale{1};
    double m_now{};
    double m_last{};
    float m_dt{};

    option::OptionLong m_wall{SECTION, "ley_wall", 0};
    option::OptionLong m_shape{SECTION, "ley_shape", 1};
    option::OptionLong m_labels{SECTION, "ley_labels", 0};
    option::OptionLong m_night{SECTION, "ley_dark", 1};
    option::OptionLong m_drawer_mode{SECTION, "ley_drawer", 0};
    option::OptionLong m_cols{SECTION, "ley_grid", 1};
    option::OptionLong m_anim{SECTION, "ley_open", 0};
    option::OptionLong m_casc{SECTION, "ley_unlock", 0};
    option::OptionLong m_speed{SECTION, "ley_spd", 1};
    option::OptionLong m_lock_speed{SECTION, "ley_cspd", 1};
    option::OptionLong m_lock_start{SECTION, "ley_lock", 0};
    // 0 follows the wallpaper.
    option::OptionLong m_colour{SECTION, "ley_colour", 0};
    // 1 swaps what the left and the right of the status bar open.
    option::OptionLong m_swap{SECTION, "ley_swap", 0};
    option::OptionLong m_haptic{SECTION, "ley_haptic", 1};
    option::OptionLong m_back{SECTION, "ley_back", 1};
    // the tiles of the quick settings, the upper case ones are wide.
    option::OptionString m_tiles{SECTION, "ley_tiles", "WadPSvble"};
    // a picture of the user, when ley_wall is past the ones that are drawn.
    option::OptionString m_wall_file{SECTION, "ley_wall_file", ""};
    // the clock of the lock screen: its arrangement, its digits and its colour.
    option::OptionLong m_clock{SECTION, "ley_clock", 0};
    option::OptionLong m_face{SECTION, "ley_face", 0};
    option::OptionLong m_face_colour{SECTION, "ley_clock_colour", 0};
    option::OptionString m_last_app{SECTION, "ley_last", ""};

    enum class UpdateState { None, Checking, Latest, Available, Failed };
    UpdateState m_update{};
    std::string m_update_version{}, m_update_url{};
    bool m_update_started{}, m_update_tell{};
    option::OptionLong m_update_auto{SECTION, "ley_update", 1};
    // the version that was told about. it is told once.
    option::OptionString m_update_told{SECTION, "ley_update_told", ""};

    // where each homebrew is in the list of the menu.
    std::unordered_map<std::string, u32> m_index{};
    std::unordered_map<std::string, NVGcolor> m_colours{};
    std::unordered_map<std::string, std::string> m_fitted{};

    std::vector<std::vector<Item>> m_pages{};
    std::vector<std::string> m_dock{};
    std::map<std::string, Folder> m_folders{};
    std::vector<Cell> m_cells{};
    int m_page_count{1};
    bool m_loaded{};

    std::string m_focus{};
    Rect m_ring{};
    bool m_ring_valid{};
    bool m_pad{true};
    int m_page{};
    float m_scroll{};
    double m_page_motion{-10.0};
    std::unordered_map<std::string,int> m_small_icons;

    bool m_edit{};
    Tween m_edit_tween{};
    std::set<std::string> m_selected{};
    int m_sort{};

    Tween m_drawer{};
    std::vector<std::string> m_drawer_items{};
    std::string m_query{};
    int m_drawer_focus{};
    float m_drawer_scroll{}, m_drawer_target{};
    double m_drawer_start{};

    std::string m_folder{};
    Rect m_folder_from{};
    Tween m_folder_tween{};
    int m_folder_focus{};

    Tween m_panel{};
    int m_panel_focus{};
    bool m_power{};
    bool m_tile_edit{};

    bool m_locked{};
    Tween m_lock{};
    // the lock screen hides what is behind it while it comes down.
    bool m_lock_cover{};
    double m_cascade{-100};

    std::vector<Window> m_windows{};
    std::string m_current{};
    bool m_launching{};
    double m_launched{};
    Tween m_away{};
    std::vector<Event> m_events{};
    std::string m_bounce{};
    double m_bounce_start{};

    int m_category{};
    bool m_in_pane{};
    int m_row{};
    // where the ring is in a row with many lines.
    int m_part{};
    float m_pane_scroll{}, m_pane_target{};
    float m_list_scroll{}, m_list_target{};
    // how fast a list moves under the finger, and whether it still does after it.
    float m_fling{}, m_fling_at{};
    bool m_flung{};
    std::string m_resize{};

    std::string m_message{};
    Tween m_island{};
    double m_island_end{};

    Drag m_drag{};
    bool m_touching{};
    bool m_long_press{};
    double m_touch_start{};
    float m_drag_from{};
    bool m_drag_ready{};
    std::function<void(float)> m_slide{};
    Rect m_slide_box{};
    // the arrow of the back gesture: how far, from which side, and where.
    Tween m_arrow{};
    bool m_arrow_right{};
    float m_arrow_y{};

    Carry m_carry{};
    // how far an item still is from its place.
    std::map<std::string, Motion> m_shift{};
    double m_hold{-1};
    bool m_hold_seen{};

    std::vector<std::string> m_walls{};
    std::map<std::string, int> m_wall_thumbs{};
    bool m_thumb_read{};
    std::string m_wall_loaded{};
    int m_wall_image{};
    float m_wall_bright{}, m_wall_light{}, m_wall_hue{262};
    int m_face_loaded{}, m_face_image{}, m_faces_image{};
    std::vector<MistClock> m_mist{};
    std::map<std::string, MistFont> m_mist_fonts{};
    bool m_mist_read{};
    // they are drawn in a tile of the settings, and not on the wallpaper.
    bool m_mist_tile{};
    // what the page of the lock screen shows: the clocks, or the digits.
    option::OptionLong m_contrast{SECTION,"ley_contrast",0};
    int m_last_contrast{};
    bool m_style_lock{};
    std::vector<std::string> m_sorted_apps;
    bool m_games{};
    u64 m_game_id{};
    struct GameStats {std::string version,space;};
    std::map<u64,GameStats> m_stats;
    void SwitchTab(bool games);
    void GameDetails(u64 id);
    void ReadStats(u64 id);
    std::vector<u64> m_titles;
    std::map<u64,int> m_covers;
    bool m_titles_init{},m_titles_read{},m_titles_error{};
    void RefreshTitles();
    std::string m_info_id;
    int m_saved_row{};
    float m_saved_scroll{};
    void AppDetails(const std::string& id);
    int m_detail{},m_before[4]{};
    void Detail(int n,bool apply=false);
    option::OptionLong m_width{SECTION,"ley_dial_width",1};
    option::OptionLong m_files_added{SECTION,"ley_files_v12",0};
    int m_lock_tab{};

    Device m_device{};
    double m_device_time{-100};
    theme::Scheme m_theme{};
    theme::Scheme m_wall_theme[4]{};

    u32 m_battery{};
    bool m_charging{};
    bool m_has_battery{};
    double m_battery_time{-100};
    PolledData m_data{};
};

} // namespace sphaira::ui::menu::homebrew
