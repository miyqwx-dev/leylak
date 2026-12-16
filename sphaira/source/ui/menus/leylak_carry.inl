// moving what is on the home screen, by touch and with the controller. a part of leylak.cpp.

// 1 when A was pressed shortly, 2 as soon as it was held long enough.
auto Launcher::HoldA(const Controller& c) -> int {
    m_hold_seen = true;
    if (c.GotDown(Button::A)) {
        m_hold = m_now;
        return 0;
    }
    if (m_hold < 0) return 0;
    if (c.GotDown(Button::ANY_DIRECTION) || c.GotDown(Button::B)) {
        m_hold = -1;
        return 0;
    }
    if (!c.GotHeld(Button::A)) {
        m_hold = -1;
        return 1;
    }
    if (m_now - m_hold < .45) return 0;
    m_hold = -1;
    return 2;
}

// from the screen to the page, which is smaller while it is edited.
void Launcher::OnPage(float& x, float& y) {
    if (!m_edit) return;
    x = (x - W / 2) / EDIT_SCALE + W / 2;
    y = (y - EDIT_Y) / EDIT_SCALE + PAGE_Y;
}

// takes what is at that place in the hand. it stays where it is until it moves.
auto Launcher::Lift(float x, float y) -> bool {
    m_carry = {};
    const auto take = [this](const Item& item, const std::string& key = {}) {
        m_carry.item = item;
        m_carry.key = key;
        m_carry.lifted = true;
    };
    if (!m_folder.empty()) {
        const auto& apps = m_folders[m_folder].apps;
        for (size_t i = 0; i < apps.size() && !m_carry.lifted; i++) {
            if (!FolderCell(i).Has(x, y) || !FolderPanel().Has(x, y)) continue;
            m_folder_focus = i;
            take({Kind::App, apps[i]});
        }
    } else if (m_drawer.to > 0) {
        for (size_t i = 0; i < m_drawer_items.size() && y > DRAWER_TOP && !m_carry.lifted; i++) {
            auto cell = DrawerCell(i);
            cell.y -= m_drawer_scroll;
            if (!cell.Has(x, y)) continue;
            m_drawer_focus = i;
            take({Kind::App, m_drawer_items[i]});
        }
    } else {
        float px = x, py = y;
        OnPage(px, py);
        for (const auto& cell : m_cells) {
            if (!cell.dock && cell.page != m_page) continue;
            if (cell.dock ? !cell.box.Has(x, y) : !cell.box.Has(px, py)) continue;
            m_focus = cell.key;
            take(cell.item, cell.key);
            break;
        }
    }
    m_carry.x = x;
    m_carry.y = y;
    return m_carry.lifted;
}

// now it moves: an app of the drawer or of a folder gets a place on the page.
void Launcher::StartCarry(bool pad) {
    m_carry.active = true;
    m_carry.pad = pad;
    m_carry.pages = m_pages;
    m_carry.dock = m_dock;
    m_carry.folders = m_folders;
    m_carry.page = m_page;
    const bool from_folder = !m_folder.empty(), from_drawer = m_drawer.to > 0;
    const auto item = m_carry.item;
    if (from_folder || from_drawer) {
        if (from_folder) CloseFolder();
        if (from_drawer) CloseDrawer();
        if (from_drawer && std::ranges::contains(m_dock, item.id)) {
            m_carry.key = "d:" + item.id;
        } else {
            RemoveFromHome(item.id);
            m_pages[std::clamp<int>(m_page, 0, m_pages.size() - 1)].push_back(item);
            m_carry.key = "a:" + item.id;
            Reflow();
        }
    }
    m_focus = m_carry.key;
    if (const auto cell = FindCell(m_carry.key); cell && !cell->dock) m_page = cell->page;
    m_ring_valid = false;
    m_selected.clear();
}

// places the items again, and lets them glide from where they were.
void Launcher::Reflow() {
    struct Place { int page; bool dock; float x, y; };
    std::map<std::string, Place> before;
    for (const auto& c : m_cells) {
        const auto it = m_shift.find(c.key);
        const auto at = it == m_shift.end() ? Motion{} : it->second;
        before[c.key] = {c.page, c.dock, c.icon.x + at.x, c.icon.y + at.y};
    }
    Rebuild();
    m_shift.clear();
    for (const auto& c : m_cells) {
        const auto it = before.find(c.key);
        if (it == before.end() || it->second.dock != c.dock || (!c.dock && it->second.page != c.page)) continue;
        const float x = it->second.x - c.icon.x, y = it->second.y - c.icon.y;
        if (std::abs(x) + std::abs(y) > 1) m_shift[c.key] = {x, y};
    }
}

auto Launcher::PlaceOf(const Item& item, int page) -> int {
    const auto& items = m_pages[page];
    return std::ranges::find_if(items, [&](const Item& i) { return i.id == item.id && i.kind == item.kind; }) - items.begin();
}

// the item goes to a place in the dock, or on a page.
void Launcher::MoveTo(bool dock, int page, int index) {
    const auto item = m_carry.item;
    if (item.kind == Kind::App) std::erase(m_dock, item.id);
    for (auto& p : m_pages) std::erase_if(p, [&](const Item& i) { return i.kind == item.kind && i.id == item.id; });
    if (dock) {
        m_dock.insert(m_dock.begin() + std::clamp<int>(index, 0, m_dock.size()), item.id);
    } else {
        while (page >= int(m_pages.size())) m_pages.emplace_back();
        auto& p = m_pages[page];
        p.insert(p.begin() + std::clamp<int>(index, 0, p.size()), item);
    }
    m_carry.key = (dock ? "d:" : item.kind == Kind::App ? "a:" : item.kind == Kind::Folder ? "f:" : "w:") + item.id;
    Reflow();
    m_focus = m_carry.key;
    if (const auto cell = FindCell(m_carry.key); cell && !cell->dock) m_page = cell->page;
    Haptic(.15f);
}

void Launcher::FlipCarry(int by) {
    const auto cell = FindCell(m_carry.key);
    if (!cell) return;
    const int from = cell->dock ? m_page : cell->page, to = from + by;
    const bool alone = !cell->dock && m_pages[from].size() < 2;
    if (to < 0 || to > m_page_count || (to == m_page_count && alone)) return;
    MoveTo(false, to, by > 0 ? 0 : 1000);
}

auto Launcher::CanRemove() -> bool {
    return m_carry.item.kind != Kind::App || !m_drawer_mode.Get();
}

// what is under the finger decides where it goes.
void Launcher::Hover(float x, float y) {
    auto& c = m_carry;
    c.x = x;
    c.y = y;
    const bool app = c.item.kind == Kind::App;
    const auto wait = [&](const std::string& key, float time) {
        if (c.dwell_key != key) {
            c.dwell_key = key;
            c.dwell = m_now;
        }
        return m_now - c.dwell > time;
    };

    const bool remove = y < 62 && std::abs(x - W / 2) < 150 && CanRemove();
    if (remove != c.remove) Haptic(.3f);
    c.remove = remove;
    if (remove) {
        c.into.clear();
        return;
    }
    const auto own = FindCell(c.key);
    if (!own) return;
    if (y < DOCK_Y - 4 && (x < 36 || x > W - 36)) {
        c.into.clear();
        if (wait("edge", .5f)) {
            FlipCarry(x < W / 2 ? -1 : 1);
            c.dwell = m_now + .35;
        }
        return;
    }
    if (y > DOCK_Y - 4) {
        c.into.clear();
        if (!app) return;
        const int others = int(m_dock.size()) - own->dock;
        if (others >= int(DOCK_MAX)) return;
        const float start = W / 2 - DOCK_SLOT * (others + 1) / 2.f;
        const int index = std::clamp<int>((x - start) / DOCK_SLOT, 0, others);
        const int now = own->dock ? std::ranges::find(m_dock, c.item.id) - m_dock.begin() : -1;
        if (index != now && wait("dock" + std::to_string(index), .1f)) MoveTo(true, 0, index);
        return;
    }

    float px = x, py = y;
    OnPage(px, py);
    const Cell* on = nullptr;
    for (const auto& cell : m_cells) {
        if (!cell.dock && cell.page == m_page && cell.box.Has(px, py)) on = &cell;
    }
    if (on && on->key == c.key) {
        c.into.clear();
        c.dwell_key.clear();
        return;
    }
    if (!on) {
        // past the last one.
        c.into.clear();
        const auto& page = m_pages[std::clamp<int>(m_page, 0, m_pages.size() - 1)];
        const bool last = !own->dock && own->page == m_page && !page.empty() && page.back().id == c.item.id;
        if (!last && wait("end", .2f)) MoveTo(false, m_page, 1000);
        return;
    }
    const auto& icon = on->icon;
    const bool middle = std::abs(px - icon.x - icon.w / 2) < icon.w * .3f && std::abs(py - icon.y - icon.h / 2) < icon.h * .34f;
    if (app && middle && on->item.kind != Kind::Clock) {
        if (c.into != on->key && wait("in" + on->key, .2f)) {
            c.into = on->key;
            Haptic(.3f);
        }
        return;
    }
    c.into.clear();
    // it may not end under the finger, as the others flow around it. it tries
    // again for a finger that rests, but not forever.
    const bool rests = c.moved && std::hypot(x - c.moved_x, y - c.moved_y) < 40;
    if (rests && (c.tries > 1 || on->key == c.target)) return;
    // passing over a large one does not move all of the page.
    if (!wait("to" + on->key, app && on->item.kind != Kind::App ? .5f : rests ? .4f : .16f)) return;
    c.tries = rests ? c.tries + 1 : 0;
    c.target = on->key;
    c.moved = true;
    c.moved_x = x;
    c.moved_y = y;
    MoveTo(false, m_page, PlaceOf(on->item, m_page));
}

void Launcher::Drop() {
    const auto c = std::exchange(m_carry, {});
    const auto item = c.item;
    Haptic(.4f);
    if (c.remove) {
        if (item.kind == Kind::App) {
            RemoveFromHome(item.id);
        } else {
            for (auto& page : m_pages) std::erase_if(page, [&](const Item& i) { return i.kind == item.kind && i.id == item.id; });
            if (item.kind == Kind::Folder) m_folders.erase(item.id);
        }
        Reflow();
        Save();
        Say("Ana ekrandan kaldırıldı");
        return;
    }
    if (const auto cell = c.into.empty() ? nullptr : FindCell(c.into)) {
        const auto target = cell->item;
        const int page = cell->page, place = PlaceOf(target, page);
        std::string folder = target.id;
        if (target.kind == Kind::App) {
            // a new folder in its place.
            int n = 1;
            while (m_folders.contains("f" + std::to_string(n))) n++;
            folder = "f" + std::to_string(n);
            for (auto& page : m_pages) {
                for (auto& i : page) if (i.kind == Kind::App && i.id == target.id) i = {Kind::Folder, folder};
            }
            m_folders[folder] = {"Klasör", {target.id}};
        }
        RemoveFromHome(item.id);
        m_folders[folder].apps.emplace_back(item.id);
        Reflow();
        if (target.kind == Kind::App) StayOn({Kind::Folder, folder}, page, place);
        m_focus = "f:" + folder;
        if (const auto at = FindCell(m_focus)) m_page = at->page;
        Save();
        return;
    }
    if (const auto cell = FindCell(c.key); cell && !c.pad) {
        // it glides from the finger into its place.
        float x = c.x, y = c.y;
        if (!cell->dock) OnPage(x, y);
        m_shift[c.key] = {x - cell->icon.x - cell->icon.w / 2, y - cell->icon.y - cell->icon.h / 2};
    }
    m_focus = c.key;
    Save();
}

void Launcher::CancelCarry() {
    const auto c = std::exchange(m_carry, {});
    m_pages = c.pages;
    m_dock = c.dock;
    m_folders = c.folders;
    m_page = c.page;
    Reflow();
}

void Launcher::UpdateCarry(Controller& c) {
    const auto found = FindCell(m_carry.key);
    if (!found) {
        CancelCarry();
        return;
    }
    const auto own = *found;
    const int dx = c.GotDown(Button::RIGHT) - c.GotDown(Button::LEFT), dy = dx ? 0 : c.GotDown(Button::DOWN) - c.GotDown(Button::UP);
    if (c.GotDown(Button::A)) {
        Drop();
    } else if (c.GotDown(Button::B)) {
        CancelCarry();
    } else if (c.GotDown(Button::X)) {
        if (CanRemove()) {
            m_carry.remove = true;
            Drop();
        } else {
            Say("Çekmecesiz modda uygulama kaldırılamaz");
        }
    } else if (c.GotDown(Button::L) || c.GotDown(Button::R)) {
        FlipCarry(c.GotDown(Button::R) ? 1 : -1);
    } else if (own.item.kind != Kind::App && (dx || dy)) {
        // a large one goes along the order, as it does not fit everywhere.
        const int to = PlaceOf(own.item, own.page) + dx + dy * 3, last = m_pages[own.page].size() - 1;
        if (dx && (to < 0 || to > last)) FlipCarry(dx);
        else MoveTo(false, own.page, std::clamp(to, 0, last));
    } else if (dx || dy) {
        std::vector<Cell> cells;
        std::vector<Rect> rects;
        int current = -1;
        for (const auto& cell : m_cells) {
            if (!cell.dock && cell.page != m_page) continue;
            if (cell.key == own.key) current = cells.size();
            cells.emplace_back(cell);
            rects.emplace_back(cell.box);
        }
        const int next = Navigate(rects, current, dx, dy);
        if (next < 0) {
            if (dx && !own.dock) FlipCarry(dx);
            else if (dy > 0 && m_dock.empty()) MoveTo(true, 0, 0);
            else if (dy < 0 && own.dock) MoveTo(false, m_page, 1000);
        } else if (cells[next].dock && !own.dock && m_dock.size() >= DOCK_MAX) {
            Say("Dock dolu");
        } else if (cells[next].dock) {
            MoveTo(true, 0, std::ranges::find(m_dock, cells[next].item.id) - m_dock.begin());
        } else {
            MoveTo(false, m_page, PlaceOf(cells[next].item, m_page));
        }
    }
}

// what is in the hand, over everything on the home screen.
void Launcher::DrawCarry() {
    if (!m_carry.active) return;
    const auto found = FindCell(m_carry.key);
    if (!found) return;
    auto cell = *found;
    const float edit = cell.dock ? 0 : m_edit_tween.Get(m_now), shrink = Lerp(1, EDIT_SCALE, edit);
    if (m_carry.pad) {
        float x = cell.icon.x + cell.icon.w / 2, y = cell.icon.y + cell.icon.h / 2;
        if (!cell.dock) {
            x = (x - W / 2) * shrink + W / 2 + (cell.page - m_scroll) * W;
            y = (y - PAGE_Y) * shrink + Lerp(PAGE_Y, EDIT_Y, edit);
        }
        const float f = m_carry.drawn ? 1 - std::exp(-20 * m_dt) : 1;
        m_carry.x = Lerp(m_carry.x, x, f);
        m_carry.y = Lerp(m_carry.y, y - 10, f);
    }
    m_carry.drawn = true;
    m_carry.grow += (1 - m_carry.grow) * (1 - std::exp(-16 * m_dt));
    const float scale = shrink * (1 + (m_carry.into.empty() ? .12f : -.25f) * m_carry.grow);

    const float w = cell.icon.w, h = cell.icon.h;
    cell.icon.x = -w / 2;
    cell.icon.y = -h / 2;
    const Rect r = cell.icon;
    Layer layer{*this, m_carry.remove ? .5f : .96f};
    nvgTranslate(m_vg, m_carry.x, m_carry.y);
    nvgScale(m_vg, scale, scale);
    const auto shadow = nvgBoxGradient(m_vg, r.x + 4, r.y + 12, w - 8, h - 4, std::min(r.r, w / 2), 30, nvgRGBAf(0, 0, 0, .42f), nvgRGBAf(0, 0, 0, 0));
    Fill({r.x - 40, r.y - 30, w + 80, h + 90, 0}, shadow);
    DrawItem(cell);
    if (!m_carry.pad) return;
    nvgBeginPath(m_vg);
    nvgRoundedRect(m_vg, r.x - 6, r.y - 6, w + 12, h + 12, std::min(r.r + 6, (w + 12) / 2));
    nvgStrokeWidth(m_vg, 3.5f);
    nvgStrokeColor(m_vg, m_theme.primary);
    nvgStroke(m_vg);
}

void Launcher::DrawCarryTools() {
    if (!m_carry.active || m_carry.pad || !CanRemove()) return;
    const bool on = m_carry.remove;
    const float w = on ? 214 : 194, h = on ? 58 : 52;
    Fill({W / 2 - w / 2, 34 - h / 2, w, h, h / 2}, on ? theme::Tone(25, 55, m_theme.night ? 75 : 45) : m_theme.highest);
    const auto c = !on ? m_theme.ink : m_theme.night ? nvgRGB(60, 8, 8) : White();
    Glyph(glyph::TRASH, W / 2 - 44, 34, 29, c);
    Text(W / 2 - 20, 34, 24, c, "Kaldır");
}
