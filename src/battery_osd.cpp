#include "nexus/ui/battery_osd.hpp"

namespace nexus::ui {
bool show_battery_osd(gdi_engine::TextToast &toast, HWND reference, const BatteryOsdModel &model) noexcept {
    if (model.percent < 0 || model.percent > 100)
        return false;
    return toast.show_battery(reference, model.percent, model.connected, battery_osd_duration_ms);
}
}
