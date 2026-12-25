#pragma once
#include <GDIToast.hpp>

namespace nexus::ui {
// View model: the application adapts its hardware event into this.
struct BatteryOsdModel {
    bool connected;
    int percent; // 0..100
    const wchar_t *source = nullptr; // Optional confirmed adapter type
};

inline constexpr unsigned battery_osd_duration_ms = 1500;

// Same presentation in every application. UI thread only.
bool show_battery_osd(gdi_engine::TextToast &toast, HWND reference, const BatteryOsdModel &model) noexcept;
}
