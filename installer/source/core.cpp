#include "core.hpp"

#include <switch.h>
#include <curl/curl.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace core {
namespace {

const std::string MENU = "sdmc:/hbmenu.nro";
const std::string MENU_NEW = "sdmc:/hbmenu.nro.new";
const std::string MENU_OLD = "sdmc:/hbmenu.nro.old";
const std::string DIR = "sdmc:/switch/Leylak";
const std::string LEYLAK = DIR + "/Leylak.nro";
const std::string PART = DIR + "/Leylak.nro.part";
// not named .nro, so that no menu lists it as an app.
const std::string BACKUP = DIR + "/hbmenu.backup";
const std::string BACKUP_NEW = DIR + "/hbmenu.backup.new";
// Sphaira and Leylak keep the old menu here when they replace it by themselves.
const std::string OTHER_BACKUP = "sdmc:/switch/hbmenu.nro";

std::string g_url = "https://github.com/miyqwx-dev/leylak/releases/latest/download/Leylak.nro";
std::string g_latest = "https://github.com/miyqwx-dev/leylak/releases/latest";

struct File {
    FILE* f;
    File(const std::string& path, const char* mode) : f{std::fopen(path.c_str(), mode)} {}
    ~File() { if (f) std::fclose(f); }
    File(const File&) = delete;
    auto Close() -> bool { const auto rc = f && !std::fclose(f); f = nullptr; return rc; }
    auto At(u64 offset, void* out, size_t size) -> bool { return !std::fseek(f, offset, SEEK_SET) && std::fread(out, 1, size, f) == size; }
};

auto Exists(const std::string& path) -> bool {
    struct stat st;
    return !stat(path.c_str(), &st);
}

auto Remove(const std::string& path) -> bool {
    return !Exists(path) || !unlink(path.c_str());
}

void Commit() {
    fsdevCommitDevice("sdmc");
}

auto Same(const std::string& a, const std::string& b) -> bool {
    File x{a, "rb"}, y{b, "rb"};
    if (!x.f || !y.f) return false;
    std::vector<u8> p(1 << 18), q(p.size());
    for (;;) {
        const auto n = std::fread(p.data(), 1, p.size(), x.f), m = std::fread(q.data(), 1, q.size(), y.f);
        if (n != m || std::memcmp(p.data(), q.data(), n)) return false;
        if (n < p.size()) return !std::ferror(x.f) && !std::ferror(y.f);
    }
}

// copies and reads it back: a bad sd card must not leave a broken menu.
auto Copy(const std::string& from, const std::string& to) -> bool {
    Remove(to);
    bool ok{};
    {
        File in{from, "rb"}, out{to, "wb"};
        if (in.f && out.f) {
            std::vector<u8> buf(1 << 18);
            size_t n;
            ok = true;
            while (ok && (n = std::fread(buf.data(), 1, buf.size(), in.f))) ok = std::fwrite(buf.data(), 1, n, out.f) == n;
            ok = !std::ferror(in.f) && out.Close() && ok;
        }
    }
    Commit();
    if (ok && Same(from, to)) return true;
    Remove(to);
    return false;
}

// the old menu stays until the new one is complete on the sd card.
auto Replace(const std::string& from) -> bool {
    if (!Copy(from, MENU_NEW)) return false;
    const bool had = Exists(MENU);
    if (!Remove(MENU_OLD) || (had && std::rename(MENU.c_str(), MENU_OLD.c_str()))) {
        Remove(MENU_NEW);
        return false;
    }
    if (std::rename(MENU_NEW.c_str(), MENU.c_str())) {
        if (had) std::rename(MENU_OLD.c_str(), MENU.c_str());
        Remove(MENU_NEW);
        Commit();
        return false;
    }
    Remove(MENU_OLD);
    Commit();
    return true;
}

auto OnWrite(char* data, size_t size, size_t count, void* file) -> size_t {
    return std::fwrite(data, size, count, static_cast<FILE*>(file));
}

auto OnProgress(void* job, curl_off_t total, curl_off_t now, curl_off_t, curl_off_t) -> int {
    if (total > 1 << 20) static_cast<Job*>(job)->progress = .75f * now / total;
    return 0;
}

// gets the newest Leylak. the copy on the sd card is only changed by a complete one.
auto Download(Job& job) -> bool {
    bool ok{};
    {
        File out{PART, "wb"};
        CURL* c = out.f ? curl_easy_init() : nullptr;
        if (!c) return false;
        curl_easy_setopt(c, CURLOPT_URL, g_url.c_str());
        curl_easy_setopt(c, CURLOPT_USERAGENT, "Leylak-Installer/1.0.0");
        curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(c, CURLOPT_MAXREDIRS, 5L);
#ifndef TEST
        curl_easy_setopt(c, CURLOPT_PROTOCOLS, static_cast<long>(CURLPROTO_HTTPS));
        curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS, static_cast<long>(CURLPROTO_HTTPS));
#endif
        curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L);
        curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 12L);
        curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 64L);
        curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 20L);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, OnWrite);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, out.f);
        curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, OnProgress);
        curl_easy_setopt(c, CURLOPT_XFERINFODATA, &job);
        ok = curl_easy_perform(c) == CURLE_OK;
        curl_easy_cleanup(c);
        ok = out.Close() && ok;
    }
    Commit();
    const auto got = ok ? Read(PART) : Nro{};
    // the release always wins: builds from before 1.0.0 have higher numbers.
    ok = got.ok && got.name == "Leylak" && Remove(LEYLAK) && !std::rename(PART.c_str(), LEYLAK.c_str());
    Remove(PART);
    Commit();
    return ok;
}

} // namespace

// an nro has its size in its header, and the sizes of its icon, nacp and romfs after the code.
auto Read(const std::string& path) -> Nro {
    File file{path, "rb"};
    if (!file.f || std::fseek(file.f, 0, SEEK_END)) return {};
    const u64 size = std::ftell(file.f);
    u32 head[4];
    if (size < 0x80 || !file.At(0x10, head, sizeof(head)) || head[0] != 0x304F524E || head[2] < 0x80 || head[2] > size) return {};

    Nro nro{.ok = true};
    const u64 base = head[2];
    struct { u32 magic, version; struct { u64 offset, size; } icon, nacp, romfs; } assets;
    if (size - base < sizeof(assets)) return nro;
    if (!file.At(base, &assets, sizeof(assets)) || assets.magic != 0x54455341) return nro;
    for (const auto& a : {assets.icon, assets.nacp, assets.romfs}) {
        if (a.offset > size - base || a.size > size - base - a.offset) return {};
    }
    if (assets.nacp.size < 0x4000) return nro;

    std::vector<char> nacp(0x4000);
    if (!file.At(base + assets.nacp.offset, nacp.data(), nacp.size())) return {};
    for (int i = 0; i < 16 && nro.name.empty(); i++) {
        nro.name.assign(nacp.data() + i * 0x300, strnlen(nacp.data() + i * 0x300, 0x200));
    }
    nro.version.assign(nacp.data() + 0x3060, strnlen(nacp.data() + 0x3060, 0x10));
    return nro;
}

auto Look() -> State {
    // the power went off between two renames.
    if (!Exists(MENU) && Exists(MENU_OLD)) std::rename(MENU_OLD.c_str(), MENU.c_str());

    State s;
    s.menu = Read(MENU);
    s.leylak = Read(LEYLAK);
    if (s.leylak.name != "Leylak") s.leylak = {};
    s.active = s.menu.ok && s.menu.name == "Leylak";
    for (const auto& path : {BACKUP, OTHER_BACKUP}) {
        if (const auto nro = Read(path); nro.ok && nro.name != "Leylak") {
            s.backup = nro;
            s.backup_path = path;
            break;
        }
    }
    return s;
}

// the page of the newest release leads to .../releases/tag/v1.0.0.
auto Latest(const std::atomic<bool>& stop) -> std::string {
    const auto c = curl_easy_init();
    if (!c) return {};
    curl_easy_setopt(c, CURLOPT_URL, g_latest.c_str());
    curl_easy_setopt(c, CURLOPT_USERAGENT, "Leylak-Installer/1.0.0");
    curl_easy_setopt(c, CURLOPT_NOBODY, 1L);
#ifndef TEST
    curl_easy_setopt(c, CURLOPT_PROTOCOLS, static_cast<long>(CURLPROTO_HTTPS));
#endif
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 8L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 12L);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, +[](void* stop, curl_off_t, curl_off_t, curl_off_t, curl_off_t) -> int { return *static_cast<const std::atomic<bool>*>(stop); });
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &stop);
    std::string version;
    const char* to{};
    if (curl_easy_perform(c) == CURLE_OK && curl_easy_getinfo(c, CURLINFO_REDIRECT_URL, &to) == CURLE_OK && to) {
        const std::string url{to}, tag{"/releases/tag/v"};
        if (const auto at = url.find(tag); at != std::string::npos) version = url.substr(at + tag.size());
    }
    curl_easy_cleanup(c);
    return version;
}

void Install(Job& job) {
    mkdir("sdmc:/switch", 0777);
    mkdir(DIR.c_str(), 0777);
    job.offline = !Download(job);
    job.progress = .75f;

    auto s = Look();
    if (!s.leylak.ok) {
        job.error = Error::NoLeylak;
        return;
    }
    // a menu that is not Leylak is always the one to come back to.
    if (Exists(MENU) && !s.active) {
        if (!Copy(MENU, BACKUP_NEW) || !Remove(BACKUP) || std::rename(BACKUP_NEW.c_str(), BACKUP.c_str())) {
            job.error = Error::Backup;
            return;
        }
        Commit();
    }
    job.progress = .88f;
    if (!Replace(LEYLAK)) {
        job.error = Error::Write;
        return;
    }
    job.progress = 1;
}

void Restore(Job& job) {
    const auto s = Look();
    job.progress = .2f;
    if (!s.backup.ok) {
        job.error = Error::NoBackup;
        return;
    }
    if (!Replace(s.backup_path)) {
        job.error = Error::Write;
        return;
    }
    Remove(s.backup_path);
    Commit();
    job.progress = 1;
}

#ifdef TEST
void SetUrl(const std::string& url) { g_url = url; g_latest = url.substr(0, url.rfind('/')) + "/latest"; }
#endif

} // namespace core
