#include "ui/menus/leylak_device.hpp"
#include "log.hpp"

#include <algorithm>
#include <cmath>

namespace sphaira::ui::menu::homebrew {

Device::Device() {
    m_lbl = R_SUCCEEDED(lblInitialize());
    m_audctl = R_SUCCEEDED(audctlInitialize());
    if (m_audctl) {
        if (R_FAILED(audctlGetTargetVolumeMin(&m_volume_min))) m_volume_min = 0;
        if (R_FAILED(audctlGetTargetVolumeMax(&m_volume_max)) || m_volume_max <= m_volume_min) m_volume_max = m_volume_min + 15;
    }
    Refresh();
}

Device::~Device() {
    if (m_rumble_end) Rumble(0, 0);
    if (m_audctl) audctlExit();
    if (m_lbl) lblExit();
}

void Device::Refresh() {
    if (m_lbl) {
        has_brightness = R_SUCCEEDED(lblGetCurrentBrightnessSetting(&brightness));
        brightness = std::clamp(brightness, 0.f, 1.f);
        has_auto = R_SUCCEEDED(lblIsAutoBrightnessControlEnabled(&auto_brightness));
    }
    if (m_audctl) {
        if (R_FAILED(audctlGetActiveOutputTarget(&m_target)) || m_target == AudioTarget_Invalid) {
            if (R_FAILED(audctlGetDefaultTarget(&m_target)) || m_target == AudioTarget_Invalid) m_target = AudioTarget_Speaker;
        }
        s32 v{};
        has_volume = R_SUCCEEDED(audctlGetTargetVolume(&v, m_target));
        // a step is not exact: keep what the slider was set to.
        if (has_volume && std::lround(m_volume_min + volume * (m_volume_max - m_volume_min)) != v) {
            volume = std::clamp(float(v - m_volume_min) / (m_volume_max - m_volume_min), 0.f, 1.f);
        }
        if (R_FAILED(audctlIsTargetMute(&mute, m_target))) mute = false;
    }
    bool wireless{};
    has_airplane = R_SUCCEEDED(nifmIsWirelessCommunicationEnabled(&wireless));
    airplane = has_airplane && !wireless;
}

void Device::SetBrightness(float v) {
    if (!has_brightness) return;
    brightness = std::clamp(v, 0.f, 1.f);
    lblSetCurrentBrightnessSetting(brightness);
    if (!auto_brightness) lblApplyCurrentBrightnessSettingToBacklight();
}

void Device::SaveBrightness() {
    if (has_brightness) lblSaveCurrentSetting();
}

void Device::SetAutoBrightness(bool on) {
    const auto rc = on ? lblEnableAutoBrightnessControl() : lblDisableAutoBrightnessControl();
    if (R_FAILED(rc)) return;
    auto_brightness = on;
    SaveBrightness();
}

void Device::SetVolume(float v) {
    if (!has_volume) return;
    const auto step = [this](float value) { return s32(std::lround(m_volume_min + value * (m_volume_max - m_volume_min))); };
    const auto before = step(volume);
    volume = std::clamp(v, 0.f, 1.f);
    if (step(volume) != before) audctlSetTargetVolume(m_target, step(volume));
    if (mute && volume > 0) SetMute(false);
}

void Device::SetMute(bool on) {
    if (has_volume && R_SUCCEEDED(audctlSetTargetMute(m_target, on))) mute = on;
}

// the app has a nifm:u session, which may not change it.
auto Device::SetAirplane(bool on) -> bool {
    Service admin{}, general{};
    auto rc = smGetService(&admin, "nifm:a");
    if (R_SUCCEEDED(rc)) {
        if (hosversionBefore(3, 0, 0)) {
            rc = serviceDispatch(&admin, 4, .out_num_objects = 1, .out_objects = &general);
        } else {
            const u64 reserved = 0;
            rc = serviceDispatchIn(&admin, 5, reserved, .in_send_pid = true, .out_num_objects = 1, .out_objects = &general);
        }
        if (R_SUCCEEDED(rc)) {
            const u8 wireless = !on;
            rc = serviceDispatchIn(&general, 16, wireless);
            serviceClose(&general);
        }
        serviceClose(&admin);
    }
    if (R_FAILED(rc)) {
        log_write("[LEYLAK] failed to set the airplane mode: 0x%X\n", R_VALUE(rc));
        return false;
    }
    airplane = on;
    return true;
}

void Device::Rumble(float low, float high) {
    HidVibrationValue values[2];
    for (auto& v : values) v = {low, 160.f, high, 320.f};
    if (m_handle_count) hidSendVibrationValues(m_handles, values, m_handle_count);
}

void Device::Haptic(float strength) {
    // the controller in use may have changed.
    auto id = HidNpadIdType_Handheld;
    u32 style = hidGetNpadStyleSet(id);
    if (!style) {
        id = HidNpadIdType_No1;
        style = hidGetNpadStyleSet(id);
    }
    static constexpr struct { HidNpadStyleTag tag; s32 count; } styles[]{
        {HidNpadStyleTag_NpadHandheld, 2}, {HidNpadStyleTag_NpadFullKey, 2}, {HidNpadStyleTag_NpadJoyDual, 2},
        {HidNpadStyleTag_NpadJoyLeft, 1}, {HidNpadStyleTag_NpadJoyRight, 1},
    };
    const u64 key = u64(id) << 32 | style;
    if (key != m_style) {
        m_style = key;
        m_handle_count = 0;
        for (const auto& s : styles) {
            if (!(style & s.tag)) continue;
            if (R_SUCCEEDED(hidInitializeVibrationDevices(m_handles, s.count, id, s.tag))) m_handle_count = s.count;
            break;
        }
    }
    if (!m_handle_count) return;
    Rumble(strength * .35f, strength);
    m_rumble_end = armGetSystemTick() + armNsToTicks(22'000'000);
}

void Device::Tick() {
    if (m_rumble_end && armGetSystemTick() >= m_rumble_end) {
        m_rumble_end = 0;
        Rumble(0, 0);
    }
}

auto Device::Power(bool reboot) -> bool {
    if (R_FAILED(spsmInitialize())) return false;
    const auto rc = spsmShutdown(reboot);
    spsmExit();
    return R_SUCCEEDED(rc);
}

} // namespace sphaira::ui::menu::homebrew
