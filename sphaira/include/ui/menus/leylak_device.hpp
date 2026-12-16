#pragma once

#include <switch.h>

namespace sphaira::ui::menu::homebrew {

// what the quick settings control: the screen, the sound, the radio, the
// rumble of the controllers and the power. all of it is optional, what the
// console refuses is shown as unavailable.
struct Device {
    Device();
    ~Device();

    // reads all of it again, as it also changes outside of the launcher.
    void Refresh();

    void SetBrightness(float v);
    void SaveBrightness();
    void SetAutoBrightness(bool on);
    void SetVolume(float v);
    void SetMute(bool on);
    auto SetAirplane(bool on) -> bool;
    void Haptic(float strength);
    // ends the rumble. called every frame.
    void Tick();
    static auto Power(bool reboot) -> bool;

    bool has_brightness{}, has_auto{}, has_volume{}, has_airplane{};
    float brightness{}, volume{};
    bool auto_brightness{}, mute{}, airplane{};

private:
    void Rumble(float low, float high);

    bool m_lbl{}, m_audctl{};
    AudioTarget m_target{AudioTarget_Speaker};
    s32 m_volume_min{}, m_volume_max{15};
    HidVibrationDeviceHandle m_handles[2]{};
    s32 m_handle_count{};
    u64 m_style{};
    u64 m_rumble_end{};
};

} // namespace sphaira::ui::menu::homebrew
