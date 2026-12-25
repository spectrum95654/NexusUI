#include "nexus/ui/battery_osd.hpp"

#include <cwchar>

namespace nexus::ui {
bool show_battery_osd(gdi_engine::TextToast &toast, HWND reference, const BatteryOsdModel &model) noexcept {
    if (model.percent < 0 || model.percent > 100)
        return false;
    const auto source = !model.connected ? L"Batería" :
        (model.source && *model.source ? model.source : L"Alimentación externa");
    wchar_t label[96]{};
    if (std::swprintf(label, 96, L"%ls · %d %%", source, model.percent) < 0)
        return false;
    return toast.show(reference, label, battery_osd_duration_ms);
}
}
