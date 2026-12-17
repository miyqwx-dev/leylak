// Leylak Installer: puts Leylak in the place of /hbmenu.nro, and takes it back.
#pragma once

#include <atomic>
#include <string>

namespace core {

// what is known of an nro on the sd card.
struct Nro {
    bool ok{};             // it is there and it is complete
    std::string name, version;
};

struct State {
    Nro menu;              // /hbmenu.nro
    Nro leylak;            // the copy in /switch/Leylak
    Nro backup;            // the menu that was there before Leylak
    std::string backup_path;
    bool active{};         // Leylak is the default menu
};

enum class Error {
    None,
    NoLeylak,              // no internet, and no copy on the sd card
    Backup,                // the old menu could not be kept, nothing was changed
    Write,                 // the new menu could not be written, the old one is still there
    NoBackup,
};

struct Job {
    std::atomic<float> progress{};
    std::atomic<bool> running{}, done{};
    Error error{};
    bool offline{};        // the copy of the sd card was used
};

auto Read(const std::string& path) -> Nro;
auto Look() -> State;

// the version of the newest release, like "1.0.0". empty when it could not be found out.
auto Latest(const std::atomic<bool>& stop) -> std::string;

// these take a while and run in a thread.
void Install(Job& job);
void Restore(Job& job);

} // namespace core
